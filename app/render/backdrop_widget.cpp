#include "backdrop_widget.h"

#if defined(QIMEN_VULKAN_BACKDROP)

#include "theme.h"

#include <QFile>
#include <QGuiApplication>
#include <QLibrary>
#include <rhi/qshader.h>
#include <rhi/qrhi.h>

namespace {
struct Uniforms {
    float top[4];
    float bottom[4];
    float params[4];
};
static_assert(sizeof(Uniforms) == 48);
} // namespace

BackdropWidget::BackdropWidget(QWidget* parent) : QRhiWidget(parent) {
    setApi(Api::Vulkan);
    update_colors();
    connect(&Theme::instance(), &Theme::changed, this, [this] {
        update_colors();
        update();
    });
}

bool BackdropWidget::available() {
    static const bool ok = [] {
        const bool forced_on = qEnvironmentVariableIsSet("QIMEN_VULKAN") &&
                               qEnvironmentVariableIntValue("QIMEN_VULKAN") == 1;
        // QIMEN_VULKAN=0 仅用于诊断：临时回退到 SoftwareBackdrop 软件背景。
        if (qEnvironmentVariableIsSet("QIMEN_VULKAN") &&
            qEnvironmentVariableIntValue("QIMEN_VULKAN") == 0) {
            return false;
        }
        const QString platform = QGuiApplication::platformName();
        // Qt 6.12 的 Wayland 后端下，QRhiWidget 与 QWidget 合成异常：
        // 盘面区黑屏/颜色异常。默认使用 SoftwareBackdrop（临时路径），
        // QIMEN_VULKAN=1 可强制启用 Vulkan 做验证；xcb 不受影响。
        if (platform == QLatin1String("wayland")) {
            if (!forced_on) return false;
        } else if (platform != QLatin1String("xcb")) {
            // offscreen/headless 截图与其它平台插件下不启用，保持原平涂行为。
            return false;
        }
        QLibrary lib(QStringLiteral("vulkan"), QStringLiteral("1"));
        return lib.load() && lib.resolve("vkCreateInstance") != nullptr;
    }();
    return ok;
}

void BackdropWidget::update_colors() {
    const Theme& theme = Theme::instance();
    top_ = theme.surface();
    bottom_ = top_;
    // 纸/墨主题下只保留极轻的暗角，避免把纯色底做成发灰的渐变。
    vignette_ = theme.isDark() ? 0.04f : 0.02f;
}

void BackdropWidget::initialize(QRhiCommandBuffer*) {
    QFile vs_file(QStringLiteral(":/shaders/backdrop.vert.qsb"));
    QFile fs_file(QStringLiteral(":/shaders/backdrop.frag.qsb"));
    if (!vs_file.open(QIODevice::ReadOnly) || !fs_file.open(QIODevice::ReadOnly)) return;
    vs_ = new QShader(QShader::fromSerialized(vs_file.readAll()));
    fs_ = new QShader(QShader::fromSerialized(fs_file.readAll()));
    if (!vs_->isValid() || !fs_->isValid()) return;

    ubuf_ = rhi()->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, sizeof(Uniforms));
    ubuf_->create();
    srb_ = rhi()->newShaderResourceBindings();
    srb_->setBindings({QRhiShaderResourceBinding::uniformBuffer(
        0, QRhiShaderResourceBinding::FragmentStage, ubuf_)});
    srb_->create();

    pipeline_ = rhi()->newGraphicsPipeline();
    pipeline_->setShaderStages(
        {{QRhiShaderStage::Vertex, *vs_}, {QRhiShaderStage::Fragment, *fs_}});
    pipeline_->setVertexInputLayout({});
    pipeline_->setTopology(QRhiGraphicsPipeline::Triangles);
    pipeline_->setShaderResourceBindings(srb_);
    pipeline_->setRenderPassDescriptor(renderTarget()->renderPassDescriptor());
    pipeline_->create();
}

void BackdropWidget::render(QRhiCommandBuffer* cb) {
    if (!pipeline_ || !ubuf_ || !srb_ || !renderTarget()) return;

    Uniforms u{};
    auto put = [](float* dst, const QColor& c) {
        dst[0] = float(c.redF());
        dst[1] = float(c.greenF());
        dst[2] = float(c.blueF());
        dst[3] = 1.0f;
    };
    put(u.top, top_);
    put(u.bottom, bottom_);
    const QSize size = renderTarget()->pixelSize();
    u.params[0] = float(size.width());
    u.params[1] = float(size.height());
    u.params[2] = vignette_;

    QRhiResourceUpdateBatch* batch = rhi()->nextResourceUpdateBatch();
    batch->updateDynamicBuffer(ubuf_, 0, sizeof(u), &u);

    cb->beginPass(renderTarget(), bottom_, {1.0f, 0});
    cb->setGraphicsPipeline(pipeline_);
    cb->setViewport(QRhiViewport(0, 0, size.width(), size.height()));
    cb->setShaderResources(srb_);
    cb->draw(3);
    cb->endPass(batch);
}

void BackdropWidget::releaseResources() {
    delete pipeline_;
    pipeline_ = nullptr;
    delete srb_;
    srb_ = nullptr;
    delete ubuf_;
    ubuf_ = nullptr;
    delete vs_;
    vs_ = nullptr;
    delete fs_;
    fs_ = nullptr;
}

#endif
