// 原生 Wayland 子表面分层探针（开发期工具）
//
// 验证：半透明 QWidget 顶层窗口 + wl_subsurface(place_below) 是否可见。
// 先用 wl_shm 纯色，确认分层/透明度可行后再接入 Vulkan。

#include <QApplication>
#include <QTimer>
#include <QWidget>

#include <qguiapplication_platform.h>

#include <wayland-client.h>

#include <cstdio>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>

namespace {

struct RegistryState {
    wl_compositor* compositor = nullptr;
    wl_subcompositor* subcompositor = nullptr;
    wl_shm* shm = nullptr;
};

void registry_global(void* data, wl_registry* registry, uint32_t name, const char* interface,
                     uint32_t version) {
    auto* state = static_cast<RegistryState*>(data);
    if (std::strcmp(interface, wl_compositor_interface.name) == 0) {
        state->compositor = static_cast<wl_compositor*>(
            wl_registry_bind(registry, name, &wl_compositor_interface,
                             qMin<uint32_t>(version, 6)));
    } else if (std::strcmp(interface, wl_subcompositor_interface.name) == 0) {
        state->subcompositor = static_cast<wl_subcompositor*>(
            wl_registry_bind(registry, name, &wl_subcompositor_interface, 1));
    } else if (std::strcmp(interface, wl_shm_interface.name) == 0) {
        state->shm = static_cast<wl_shm*>(
            wl_registry_bind(registry, name, &wl_shm_interface, 1));
    }
}

void registry_global_remove(void*, wl_registry*, uint32_t) {}

class TransparentWidget : public QWidget {
protected:
    void paintEvent(QPaintEvent*) override {}
};

}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    if (QGuiApplication::platformName() != QLatin1String("wayland")) {
        std::fprintf(stderr, "需要原生 Wayland，当前：%s\n",
                     QGuiApplication::platformName().toUtf8().constData());
        return 2;
    }
    auto* wayland = app.nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!wayland) return 2;
    wl_display* display = wayland->display();
    wl_compositor* compositor = wayland->compositor();

    RegistryState state;
    state.compositor = compositor;
    wl_registry* registry = wl_display_get_registry(display);
    wl_registry_listener listener{registry_global, registry_global_remove};
    wl_registry_add_listener(registry, &listener, &state);
    wl_display_roundtrip(display);
    if (!state.subcompositor || !state.shm) {
        std::fprintf(stderr, "subcompositor/shm 不可用\n");
        return 2;
    }

    TransparentWidget window;
    window.setAttribute(Qt::WA_TranslucentBackground);
    window.setAttribute(Qt::WA_NoSystemBackground);
    window.setWindowTitle(QStringLiteral("Wayland 分层探针"));
    window.resize(640, 480);
    window.show();
    app.processEvents();

    auto* parent = reinterpret_cast<wl_surface*>(window.winId());
    if (!parent) {
        std::fprintf(stderr, "winId 不是 wl_surface\n");
        return 2;
    }
    const qreal dpr = window.devicePixelRatioF();
    const int scale = qMax(1, qRound(dpr));
    const int width = window.width() * scale;
    const int height = window.height() * scale;
    const int stride = width * 4;
    const int size = stride * height;

    int fd = memfd_create("qimen-shm", MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, size) < 0) {
        std::fprintf(stderr, "memfd/ftruncate 失败\n");
        return 2;
    }
    auto* pixels = static_cast<uint32_t*>(mmap(nullptr, size, PROT_READ | PROT_WRITE,
                                               MAP_SHARED, fd, 0));
    for (int i = 0; i < width * height; ++i) pixels[i] = 0xff2020ffu;  // ARGB 红

    wl_shm_pool* pool = wl_shm_create_pool(state.shm, fd, size);
    wl_buffer* buffer = wl_shm_pool_create_buffer(pool, 0, width, height, stride,
                                                  WL_SHM_FORMAT_ARGB8888);
    wl_surface* child = wl_compositor_create_surface(state.compositor);
    wl_subsurface* subsurface = wl_subcompositor_get_subsurface(
        state.subcompositor, child, parent);
    wl_surface_set_buffer_scale(child, scale);
    wl_subsurface_set_position(subsurface, 0, 0);
    wl_subsurface_place_below(subsurface, parent);
    wl_subsurface_set_desync(subsurface);
    wl_surface_attach(child, buffer, 0, 0);
    wl_surface_damage_buffer(child, 0, 0, width, height);
    wl_surface_commit(child);
    wl_display_roundtrip(display);
    std::printf("window=%dx%d dpr=%.2f scale=%d surface=%dx%d\n", window.width(),
                window.height(), dpr, scale, width, height);

    QTimer::singleShot(8000, &app, &QCoreApplication::quit);
    return app.exec();
}
