// 原生 Wayland/Vulkan 可行性探针（开发期工具）
//
// 验证：
//   1. 从 Qt 的 QWaylandApplication 取 wl_display/compositor；
//   2. 在 Qt 顶层 wl_surface 下创建 wl_subsurface（place_below）；
//   3. 在该子表面上创建 VkSurfaceKHR 并查询 capabilities。
//
// 若成功，说明可以完全绕过 QRhiWidget，用原生 Vulkan 子表面画背景。

#include <QGuiApplication>
#include <QWindow>

#include <qguiapplication_platform.h>

#include <wayland-client.h>

#include <vulkan/vulkan.h>
#include <vulkan/vulkan_wayland.h>

#include <cstdio>
#include <cstring>
#include <vector>

namespace {

struct RegistryState {
    wl_compositor* compositor = nullptr;
    wl_subcompositor* subcompositor = nullptr;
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
    }
}

void registry_global_remove(void*, wl_registry*, uint32_t) {}

const char* vk_result_name(VkResult result) {
    switch (result) {
        case VK_SUCCESS: return "VK_SUCCESS";
        case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
        case VK_ERROR_EXTENSION_NOT_PRESENT: return "VK_ERROR_EXTENSION_NOT_PRESENT";
        case VK_ERROR_SURFACE_LOST_KHR: return "VK_ERROR_SURFACE_LOST_KHR";
        default: return "VK_ERROR_OTHER";
    }
}

}  // namespace

int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    if (QGuiApplication::platformName() != QLatin1String("wayland")) {
        std::fprintf(stderr, "需要原生 Wayland 平台，当前：%s\n",
                     QGuiApplication::platformName().toUtf8().constData());
        return 2;
    }

    auto* wayland = app.nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!wayland) {
        std::fprintf(stderr, "QWaylandApplication native interface 不可用\n");
        return 2;
    }
    wl_display* display = wayland->display();
    wl_compositor* compositor = wayland->compositor();
    if (!display || !compositor) {
        std::fprintf(stderr, "wl_display/compositor 为空\n");
        return 2;
    }
    std::printf("wl_display=%p wl_compositor=%p\n", static_cast<void*>(display),
                static_cast<void*>(compositor));

    RegistryState registry_state;
    registry_state.compositor = compositor;
    wl_registry* registry = wl_display_get_registry(display);
    wl_registry_listener listener{registry_global, registry_global_remove};
    wl_registry_add_listener(registry, &listener, &registry_state);
    wl_display_roundtrip(display);
    if (!registry_state.subcompositor) {
        std::fprintf(stderr, "wl_subcompositor 不可用\n");
        return 2;
    }

    QWindow window;
    window.setTitle(QStringLiteral("Wayland/Vulkan 探针"));
    window.resize(640, 480);
    window.create();
    window.show();
    app.processEvents();

    auto* parent_surface = reinterpret_cast<wl_surface*>(window.winId());
    if (!parent_surface) {
        std::fprintf(stderr, "winId() 不是有效的 wl_surface\n");
        return 2;
    }
    std::printf("parent wl_surface=%p (winId)\n", static_cast<void*>(parent_surface));

    wl_surface* child_surface = wl_compositor_create_surface(registry_state.compositor);
    wl_subsurface* subsurface = wl_subcompositor_get_subsurface(
        registry_state.subcompositor, child_surface, parent_surface);
    if (!child_surface || !subsurface) {
        std::fprintf(stderr, "创建 wl_subsurface 失败\n");
        return 2;
    }
    wl_subsurface_set_position(subsurface, 0, 0);
    wl_subsurface_place_below(subsurface, parent_surface);
    wl_subsurface_set_desync(subsurface);
    wl_surface_commit(child_surface);
    std::printf("wl_subsurface=%p 已 place_below 父表面\n", static_cast<void*>(subsurface));

    VkApplicationInfo app_info{};
    app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app_info.pApplicationName = "wayland_vulkan_probe";
    app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.pEngineName = "none";
    app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app_info.apiVersion = VK_API_VERSION_1_3;

    const char* extensions[] = {VK_KHR_SURFACE_EXTENSION_NAME,
                                VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME};
    VkInstanceCreateInfo instance_info{};
    instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_info.pApplicationInfo = &app_info;
    instance_info.enabledExtensionCount = 2;
    instance_info.ppEnabledExtensionNames = extensions;
    VkInstance instance = VK_NULL_HANDLE;
    VkResult result = vkCreateInstance(&instance_info, nullptr, &instance);
    if (result != VK_SUCCESS) {
        std::fprintf(stderr, "vkCreateInstance 失败：%s\n", vk_result_name(result));
        return 2;
    }

    VkWaylandSurfaceCreateInfoKHR surface_info{};
    surface_info.sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR;
    surface_info.display = display;
    surface_info.surface = child_surface;
    VkSurfaceKHR vulkan_surface = VK_NULL_HANDLE;
    result = vkCreateWaylandSurfaceKHR(instance, &surface_info, nullptr, &vulkan_surface);
    std::printf("vkCreateWaylandSurfaceKHR: %s\n", vk_result_name(result));
    if (result != VK_SUCCESS) {
        vkDestroyInstance(instance, nullptr);
        return 1;
    }

    uint32_t device_count = 0;
    vkEnumeratePhysicalDevices(instance, &device_count, nullptr);
    std::vector<VkPhysicalDevice> devices(device_count);
    vkEnumeratePhysicalDevices(instance, &device_count, devices.data());
    bool ok = false;
    for (VkPhysicalDevice device : devices) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device, &properties);
        uint32_t queue_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, nullptr);
        std::vector<VkQueueFamilyProperties> queues(queue_count);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, queues.data());
        bool present = false;
        for (uint32_t i = 0; i < queue_count; ++i) {
            VkBool32 supported = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, vulkan_surface, &supported);
            if ((queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && supported) {
                present = true;
            }
        }
        VkSurfaceCapabilitiesKHR caps{};
        VkResult caps_result =
            vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, vulkan_surface, &caps);
        uint32_t format_count = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, vulkan_surface, &format_count, nullptr);
        std::printf("device: %s present=%d caps=%s extent=%ux%u formats=%u\n",
                    properties.deviceName, present ? 1 : 0, vk_result_name(caps_result),
                    caps.currentExtent.width, caps.currentExtent.height, format_count);
        if (caps_result == VK_SUCCESS && present) ok = true;
    }

    vkDestroySurfaceKHR(instance, vulkan_surface, nullptr);
    vkDestroyInstance(instance, nullptr);
    wl_subsurface_destroy(subsurface);
    wl_surface_destroy(child_surface);
    wl_registry_destroy(registry);

    std::printf("result: %s\n", ok ? "SUBSURFACE VULKAN OK" : "FAILED");
    return ok ? 0 : 1;
}
