// 原生 Wayland/Vulkan 可视化探针（开发期工具）
//
// 验证：半透明 QWidget + wl_subsurface(place_below) + Vulkan swapchain，
// 将 QPainter 绘制的主题底色渐变上传到 swapchain 并 present。
// 截图中心应接近主题 surface 色，而不是黑屏/反相。

#include <QApplication>
#include <QImage>
#include <QPainter>
#include <QRadialGradient>
#include <QTimer>
#include <QWidget>

#include <qguiapplication_platform.h>

#include <wayland-client.h>

#include <vulkan/vulkan.h>
#include <vulkan/vulkan_wayland.h>

#include <cstdio>
#include <cstring>
#include <utility>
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

class TransparentWidget : public QWidget {
protected:
    void paintEvent(QPaintEvent*) override {}
};

QImage make_backdrop(int width, int height, int scale) {
    QImage image(width, height, QImage::Format_RGB32);
    QPainter painter(&image);
    painter.scale(scale, scale);
    const QRectF rect(0, 0, width / static_cast<qreal>(scale),
                      height / static_cast<qreal>(scale));
    const QColor surface(0xfd, 0xfd, 0xfb);
    painter.fillRect(rect, surface);
    QRadialGradient gradient(rect.center(), qMax(rect.width(), rect.height()) * 0.62);
    gradient.setColorAt(0.0, QColor(0, 0, 0, 0));
    gradient.setColorAt(0.40, QColor(0, 0, 0, 0));
    gradient.setColorAt(0.75, QColor(0, 0, 0, 5));
    gradient.setColorAt(1.0, QColor(0, 0, 0, 0));
    painter.fillRect(rect, gradient);
    return image;
}

uint32_t find_memory_type(VkPhysicalDevice physical, uint32_t type_bits,
                          VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(physical, &memory);
    for (uint32_t i = 0; i < memory.memoryTypeCount; ++i) {
        if ((type_bits & (1u << i)) &&
            (memory.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    return UINT32_MAX;
}

struct Vulkan {
    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    uint32_t queue_family = 0;
    VkQueue queue = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkExtent2D extent{};
    std::vector<VkImage> images;
    VkCommandPool command_pool = VK_NULL_HANDLE;
    VkCommandBuffer command_buffer = VK_NULL_HANDLE;
    VkBuffer staging = VK_NULL_HANDLE;
    VkDeviceMemory staging_memory = VK_NULL_HANDLE;
    VkSemaphore acquire = VK_NULL_HANDLE;
    VkSemaphore render_done = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
};

bool create_swapchain(Vulkan& v) {
    VkSurfaceCapabilitiesKHR caps{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(v.physical, v.surface, &caps);
    VkExtent2D extent = caps.currentExtent;
    if (extent.width == UINT32_MAX) {
        extent = v.extent;
        extent.width = qBound(caps.minImageExtent.width, extent.width,
                              caps.maxImageExtent.width);
        extent.height = qBound(caps.minImageExtent.height, extent.height,
                               caps.maxImageExtent.height);
    }
    v.extent = extent;

    uint32_t count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(v.physical, v.surface, &count, nullptr);
    if (count == 0) return false;
    std::vector<VkSurfaceFormatKHR> formats(count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(v.physical, v.surface, &count, formats.data());
    VkSurfaceFormatKHR chosen = formats[0];
    for (const auto& f : formats) {
        if (f.format == VK_FORMAT_B8G8R8A8_UNORM &&
            f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosen = f;
            break;
        }
    }
    v.format = chosen.format;

    uint32_t image_count = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && image_count > caps.maxImageCount) {
        image_count = caps.maxImageCount;
    }
    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = v.surface;
    info.minImageCount = image_count;
    info.imageFormat = chosen.format;
    info.imageColorSpace = chosen.colorSpace;
    info.imageExtent = v.extent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;
    if (vkCreateSwapchainKHR(v.device, &info, nullptr, &v.swapchain) != VK_SUCCESS) {
        return false;
    }
    uint32_t images = 0;
    vkGetSwapchainImagesKHR(v.device, v.swapchain, &images, nullptr);
    v.images.resize(images);
    vkGetSwapchainImagesKHR(v.device, v.swapchain, &images, v.images.data());
    return true;
}

bool setup_vulkan(Vulkan& v, wl_display* display, wl_surface* surface, QSize size,
                  int scale) {
    VkApplicationInfo app_info{};
    app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app_info.apiVersion = VK_API_VERSION_1_3;
    const char* extensions[] = {VK_KHR_SURFACE_EXTENSION_NAME,
                                VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME};
    VkInstanceCreateInfo instance_info{};
    instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_info.pApplicationInfo = &app_info;
    instance_info.enabledExtensionCount = 2;
    instance_info.ppEnabledExtensionNames = extensions;
    if (vkCreateInstance(&instance_info, nullptr, &v.instance) != VK_SUCCESS) return false;

    VkWaylandSurfaceCreateInfoKHR surface_info{};
    surface_info.sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR;
    surface_info.display = display;
    surface_info.surface = surface;
    if (vkCreateWaylandSurfaceKHR(v.instance, &surface_info, nullptr, &v.surface) !=
        VK_SUCCESS) {
        return false;
    }

    uint32_t device_count = 0;
    vkEnumeratePhysicalDevices(v.instance, &device_count, nullptr);
    std::vector<VkPhysicalDevice> devices(device_count);
    vkEnumeratePhysicalDevices(v.instance, &device_count, devices.data());
    for (VkPhysicalDevice device : devices) {
        uint32_t queue_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, nullptr);
        std::vector<VkQueueFamilyProperties> queues(queue_count);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, queues.data());
        for (uint32_t i = 0; i < queue_count; ++i) {
            VkBool32 present = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, v.surface, &present);
            if ((queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present) {
                v.physical = device;
                v.queue_family = i;
                break;
            }
        }
        if (v.physical != VK_NULL_HANDLE) break;
    }
    if (v.physical == VK_NULL_HANDLE) return false;

    float priority = 1.0f;
    VkDeviceQueueCreateInfo queue_info{};
    queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_info.queueFamilyIndex = v.queue_family;
    queue_info.queueCount = 1;
    queue_info.pQueuePriorities = &priority;
    const char* device_extensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkDeviceCreateInfo device_info{};
    device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.queueCreateInfoCount = 1;
    device_info.pQueueCreateInfos = &queue_info;
    device_info.enabledExtensionCount = 1;
    device_info.ppEnabledExtensionNames = device_extensions;
    if (vkCreateDevice(v.physical, &device_info, nullptr, &v.device) != VK_SUCCESS) {
        return false;
    }
    vkGetDeviceQueue(v.device, v.queue_family, 0, &v.queue);
    v.extent = {static_cast<uint32_t>(size.width() * scale),
                static_cast<uint32_t>(size.height() * scale)};
    if (!create_swapchain(v)) return false;

    VkCommandPoolCreateInfo pool_info{};
    pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool_info.queueFamilyIndex = v.queue_family;
    vkCreateCommandPool(v.device, &pool_info, nullptr, &v.command_pool);
    VkCommandBufferAllocateInfo alloc{};
    alloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc.commandPool = v.command_pool;
    alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc.commandBufferCount = 1;
    vkAllocateCommandBuffers(v.device, &alloc, &v.command_buffer);

    VkSemaphoreCreateInfo semaphore_info{};
    semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    vkCreateSemaphore(v.device, &semaphore_info, nullptr, &v.acquire);
    vkCreateSemaphore(v.device, &semaphore_info, nullptr, &v.render_done);
    VkFenceCreateInfo fence_info{};
    fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    vkCreateFence(v.device, &fence_info, nullptr, &v.fence);
    return true;
}

bool upload_and_present(Vulkan& v, const QImage& image) {
    const VkDeviceSize bytes = static_cast<VkDeviceSize>(v.extent.width) * v.extent.height * 4;
    if (v.staging == VK_NULL_HANDLE) {
        VkBufferCreateInfo buffer_info{};
        buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        buffer_info.size = bytes;
        buffer_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        vkCreateBuffer(v.device, &buffer_info, nullptr, &v.staging);
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(v.device, v.staging, &req);
        uint32_t type = find_memory_type(v.physical, req.memoryTypeBits,
                                         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                             VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VkMemoryAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc.allocationSize = req.size;
        alloc.memoryTypeIndex = type;
        vkAllocateMemory(v.device, &alloc, nullptr, &v.staging_memory);
        vkBindBufferMemory(v.device, v.staging, v.staging_memory, 0);
    }
    void* mapped = nullptr;
    vkMapMemory(v.device, v.staging_memory, 0, bytes, 0, &mapped);
    const int row_bytes = v.extent.width * 4;
    for (uint32_t y = 0; y < v.extent.height; ++y) {
        std::memcpy(static_cast<char*>(mapped) + y * row_bytes,
                    image.constScanLine(static_cast<int>(y)), row_bytes);
    }
    vkUnmapMemory(v.device, v.staging_memory);

    uint32_t index = 0;
    const VkResult acquire = vkAcquireNextImageKHR(v.device, v.swapchain, UINT64_MAX,
                                                    v.acquire, VK_NULL_HANDLE, &index);
    if (acquire == VK_ERROR_OUT_OF_DATE_KHR) return false;
    if (acquire != VK_SUCCESS) return false;

    vkResetCommandBuffer(v.command_buffer, 0);
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(v.command_buffer, &begin);

    VkImageMemoryBarrier to_dst{};
    to_dst.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    to_dst.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    to_dst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    to_dst.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_dst.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_dst.image = v.images[index];
    to_dst.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    to_dst.srcAccessMask = 0;
    to_dst.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(v.command_buffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                         VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1,
                         &to_dst);

    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.imageExtent = {v.extent.width, v.extent.height, 1};
    vkCmdCopyBufferToImage(v.command_buffer, v.staging, v.images[index],
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    VkImageMemoryBarrier to_present = to_dst;
    to_present.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    to_present.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    to_present.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    to_present.dstAccessMask = 0;
    vkCmdPipelineBarrier(v.command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, nullptr, 0, nullptr, 1,
                         &to_present);
    vkEndCommandBuffer(v.command_buffer);

    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &v.command_buffer;
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &v.acquire;
    const VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    submit.pWaitDstStageMask = &wait_stage;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &v.render_done;
    if (vkQueueSubmit(v.queue, 1, &submit, v.fence) != VK_SUCCESS) return false;
    vkWaitForFences(v.device, 1, &v.fence, VK_TRUE, UINT64_MAX);
    vkResetFences(v.device, 1, &v.fence);

    VkPresentInfoKHR present{};
    present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &v.render_done;
    present.swapchainCount = 1;
    present.pSwapchains = &v.swapchain;
    present.pImageIndices = &index;
    const VkResult result = vkQueuePresentKHR(v.queue, &present);
    return result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR;
}

}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    if (QGuiApplication::platformName() != QLatin1String("wayland")) {
        std::fprintf(stderr, "需要原生 Wayland\n");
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
    if (!state.subcompositor) return 2;

    TransparentWidget window;
    window.setAttribute(Qt::WA_TranslucentBackground);
    window.setAttribute(Qt::WA_NoSystemBackground);
    window.resize(640, 480);
    window.show();
    app.processEvents();
    auto* parent = reinterpret_cast<wl_surface*>(window.winId());
    const int scale = qMax(1, qRound(window.devicePixelRatioF()));
    wl_surface* child = wl_compositor_create_surface(state.compositor);
    wl_subsurface* subsurface = wl_subcompositor_get_subsurface(
        state.subcompositor, child, parent);
    wl_surface_set_buffer_scale(child, scale);
    wl_subsurface_set_position(subsurface, 0, 0);
    wl_subsurface_place_below(subsurface, parent);
    wl_subsurface_set_desync(subsurface);
    wl_surface_commit(child);

    Vulkan vulkan;
    if (!setup_vulkan(vulkan, display, child, window.size(), scale)) {
        std::fprintf(stderr, "Vulkan 初始化失败\n");
        return 1;
    }
    const QImage image = make_backdrop(vulkan.extent.width, vulkan.extent.height, scale);
    if (!upload_and_present(vulkan, image)) {
        std::fprintf(stderr, "Vulkan present 失败\n");
        return 1;
    }
    std::printf("Vulkan present OK: extent=%ux%u format=%d scale=%d\n",
                vulkan.extent.width, vulkan.extent.height, std::to_underlying(vulkan.format),
                scale);
    std::fflush(stdout);

    QTimer::singleShot(8000, &app, &QCoreApplication::quit);
    return app.exec();
}
