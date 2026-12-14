#include "wayland_vulkan_backdrop.h"

#include <QApplication>
#include <QEvent>
#include <QGuiApplication>
#include <QImage>
#include <QLibrary>
#include <QPlatformSurfaceEvent>
#include <QTimer>
#include <QWidget>
#include <QWindow>

#include <qguiapplication_platform.h>

#include <wayland-client.h>

#include "fractional-scale-v1-client-protocol.h"
#include "viewporter-client-protocol.h"

#include <vulkan/vulkan.h>
#include <vulkan/vulkan_wayland.h>

#include <cstdio>
#include <bit>
#include <cstring>
#include <vector>

#include "backdrop_image.h"
#include "theme.h"

namespace {

struct RegistryState {
    wl_compositor* compositor = nullptr;
    wl_subcompositor* subcompositor = nullptr;
    wp_viewporter* viewporter = nullptr;
    wp_fractional_scale_manager_v1* fractional_scale = nullptr;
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
    } else if (std::strcmp(interface, wp_viewporter_interface.name) == 0) {
        state->viewporter = static_cast<wp_viewporter*>(
            wl_registry_bind(registry, name, &wp_viewporter_interface, 1));
    } else if (std::strcmp(interface, wp_fractional_scale_manager_v1_interface.name) == 0) {
        state->fractional_scale = static_cast<wp_fractional_scale_manager_v1*>(
            wl_registry_bind(registry, name, &wp_fractional_scale_manager_v1_interface, 1));
    }
}

void registry_global_remove(void*, wl_registry*, uint32_t) {}

uint32_t find_memory_type(VkPhysicalDevice physical, uint32_t type_bits,
                          VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(physical, &memory);
    // x86-64-v3/ARMv9 的位扫描：只遍历置位，使用 TZCNT/CLZ 级指令。
    for (uint32_t bits = type_bits; bits != 0; bits &= bits - 1) {
        const uint32_t i = static_cast<uint32_t>(std::countr_zero(bits));
        if (i < memory.memoryTypeCount &&
            (memory.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    return UINT32_MAX;
}

}  // namespace

struct WaylandVulkanBackdrop::Impl {
    QWidget* host = nullptr;
    WaylandVulkanBackdrop* owner = nullptr;

    wl_display* display = nullptr;
    wl_compositor* compositor = nullptr;
    wl_subcompositor* subcompositor = nullptr;
    wl_registry* registry = nullptr;
    wl_surface* parent = nullptr;
    wl_surface* child = nullptr;
    wl_subsurface* subsurface = nullptr;
    wp_viewporter* viewporter = nullptr;
    wp_fractional_scale_manager_v1* fractional_manager = nullptr;
    wp_viewport* viewport = nullptr;
    wp_fractional_scale_v1* fractional = nullptr;
    wl_callback* frame_callback = nullptr;

    QWindow* window = nullptr;
    QSize logical_size;
    QSize buffer_size;
    QPoint position;
    int scale = 1;
    uint32_t scale120 = 0;
    bool attached = false;
    bool dirty = true;
    bool sync_pending = false;

    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    uint32_t queue_family = 0;
    VkQueue queue = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkExtent2D extent{};
    bool rgba_order = false;
    std::vector<VkImage> images;
    VkCommandPool command_pool = VK_NULL_HANDLE;
    VkCommandBuffer command_buffer = VK_NULL_HANDLE;
    VkBuffer staging = VK_NULL_HANDLE;
    VkDeviceMemory staging_memory = VK_NULL_HANDLE;
    VkDeviceSize staging_size = 0;
    VkSemaphore acquire = VK_NULL_HANDLE;
    VkSemaphore render_done = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;

    bool init_wayland() {
        auto* wayland = qApp->nativeInterface<QNativeInterface::QWaylandApplication>();
        if (!wayland) return false;
        display = wayland->display();
        compositor = wayland->compositor();
        if (!display || !compositor) return false;
        RegistryState state;
        state.compositor = compositor;
        registry = wl_display_get_registry(display);
        wl_registry_listener listener{registry_global, registry_global_remove};
        wl_registry_add_listener(registry, &listener, &state);
        wl_display_roundtrip(display);
        subcompositor = state.subcompositor;
        viewporter = state.viewporter;
        fractional_manager = state.fractional_scale;
        return subcompositor != nullptr;
    }

    bool ensure_native_surface() {
        QWidget* top = host->window();
        if (!top) return false;
        window = top->windowHandle();
        if (!window) {
            top->winId();
            window = top->windowHandle();
        }
        if (!window) return false;
        auto* parent_surface = reinterpret_cast<wl_surface*>(window->winId());
        if (!parent_surface) return false;
        if (parent == parent_surface && child && subsurface) return true;
        parent = parent_surface;
        destroy_native_surface();
        child = wl_compositor_create_surface(compositor);
        if (!child) return false;
        subsurface = wl_subcompositor_get_subsurface(subcompositor, child, parent);
        if (!subsurface) return false;
        if (viewporter) {
            viewport = wp_viewporter_get_viewport(viewporter, child);
        }
        if (fractional_manager) {
            fractional = wp_fractional_scale_manager_v1_get_fractional_scale(
                fractional_manager, child);
            static const wp_fractional_scale_v1_listener listener{
                [](void* data, wp_fractional_scale_v1*, uint32_t value) {
                    static_cast<Impl*>(data)->on_preferred_scale(value);
                }};
            wp_fractional_scale_v1_add_listener(fractional, &listener, this);
        }
        if (scale120 == 0 && window) {
            scale120 = static_cast<uint32_t>(
                qMax(1, qRound(window->devicePixelRatio() * 120.0)));
        }
        // 背景子表面不接受输入；父 surface 负责 Qt 控件的输入路由。
        wl_region* input = wl_compositor_create_region(compositor);
        wl_surface_set_input_region(child, input);
        wl_region_destroy(input);
        wl_subsurface_set_position(subsurface, position.x(), position.y());
        wl_subsurface_place_below(subsurface, parent);
        wl_subsurface_set_desync(subsurface);
        wl_surface_commit(child);

        VkWaylandSurfaceCreateInfoKHR info{};
        info.sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR;
        info.display = display;
        info.surface = child;
        if (instance != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(instance, surface, nullptr);
            surface = VK_NULL_HANDLE;
            if (vkCreateWaylandSurfaceKHR(instance, &info, nullptr, &surface) != VK_SUCCESS) {
                return false;
            }
        }
        return true;
    }

    void destroy_native_surface() {
        // swapchain 引用 VkSurface，必须先销毁，才能销毁 surface。
        if (device != VK_NULL_HANDLE) destroy_swapchain();
        if (frame_callback) {
            wl_callback_destroy(frame_callback);
            frame_callback = nullptr;
        }
        if (fractional) {
            wp_fractional_scale_v1_destroy(fractional);
            fractional = nullptr;
        }
        if (viewport) {
            wp_viewport_destroy(viewport);
            viewport = nullptr;
        }
        if (subsurface) {
            wl_subsurface_destroy(subsurface);
            subsurface = nullptr;
        }
        if (child) {
            wl_surface_destroy(child);
            child = nullptr;
        }
        if (instance != VK_NULL_HANDLE && surface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(instance, surface, nullptr);
            surface = VK_NULL_HANDLE;
        }
    }

    bool init_vulkan() {
        VkApplicationInfo app_info{};
        app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app_info.pApplicationName = "YinPanQiMen";
        app_info.apiVersion = VK_API_VERSION_1_4;
        const char* extensions[] = {VK_KHR_SURFACE_EXTENSION_NAME,
                                    VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME};
        VkInstanceCreateInfo instance_info{};
        instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instance_info.pApplicationInfo = &app_info;
        instance_info.enabledExtensionCount = 2;
        instance_info.ppEnabledExtensionNames = extensions;
        if (vkCreateInstance(&instance_info, nullptr, &instance) != VK_SUCCESS) {
            return false;
        }

        VkWaylandSurfaceCreateInfoKHR surface_info{};
        surface_info.sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR;
        surface_info.display = display;
        surface_info.surface = child;
        if (vkCreateWaylandSurfaceKHR(instance, &surface_info, nullptr, &surface) !=
            VK_SUCCESS) {
            return false;
        }

        uint32_t device_count = 0;
        vkEnumeratePhysicalDevices(instance, &device_count, nullptr);
        std::vector<VkPhysicalDevice> devices(device_count);
        vkEnumeratePhysicalDevices(instance, &device_count, devices.data());
        for (VkPhysicalDevice device_candidate : devices) {
            VkPhysicalDeviceProperties properties{};
            vkGetPhysicalDeviceProperties(device_candidate, &properties);
            if (properties.apiVersion < VK_API_VERSION_1_4) continue;
            uint32_t queue_count = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(device_candidate, &queue_count, nullptr);
            std::vector<VkQueueFamilyProperties> queues(queue_count);
            vkGetPhysicalDeviceQueueFamilyProperties(device_candidate, &queue_count,
                                                     queues.data());
            for (uint32_t i = 0; i < queue_count; ++i) {
                VkBool32 present = VK_FALSE;
                vkGetPhysicalDeviceSurfaceSupportKHR(device_candidate, i, surface, &present);
                if ((queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present) {
                    physical = device_candidate;
                    queue_family = i;
                    break;
                }
            }
            if (physical != VK_NULL_HANDLE) break;
        }
        if (physical == VK_NULL_HANDLE) return false;

        float priority = 1.0f;
        VkDeviceQueueCreateInfo queue_info{};
        queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue_info.queueFamilyIndex = queue_family;
        queue_info.queueCount = 1;
        queue_info.pQueuePriorities = &priority;
        const char* device_extensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

        VkPhysicalDeviceVulkan13Features features13{};
        features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
        VkPhysicalDeviceFeatures2 supported_features{};
        supported_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        supported_features.pNext = &features13;
        vkGetPhysicalDeviceFeatures2(physical, &supported_features);
        if (!features13.synchronization2) return false;

        VkDeviceCreateInfo device_info{};
        device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        device_info.pNext = &features13;
        device_info.queueCreateInfoCount = 1;
        device_info.pQueueCreateInfos = &queue_info;
        device_info.enabledExtensionCount = 1;
        device_info.ppEnabledExtensionNames = device_extensions;
        if (vkCreateDevice(physical, &device_info, nullptr, &device) != VK_SUCCESS) {
            return false;
        }
        vkGetDeviceQueue(device, queue_family, 0, &queue);

        VkCommandPoolCreateInfo pool_info{};
        pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        pool_info.queueFamilyIndex = queue_family;
        vkCreateCommandPool(device, &pool_info, nullptr, &command_pool);
        VkCommandBufferAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        alloc.commandPool = command_pool;
        alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        alloc.commandBufferCount = 1;
        vkAllocateCommandBuffers(device, &alloc, &command_buffer);

        VkSemaphoreCreateInfo semaphore_info{};
        semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        vkCreateSemaphore(device, &semaphore_info, nullptr, &acquire);
        vkCreateSemaphore(device, &semaphore_info, nullptr, &render_done);
        VkFenceCreateInfo fence_info{};
        fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        vkCreateFence(device, &fence_info, nullptr, &fence);
        return true;
    }

    void destroy_swapchain() {
        if (device == VK_NULL_HANDLE) return;
        if (swapchain != VK_NULL_HANDLE) {
            vkDestroySwapchainKHR(device, swapchain, nullptr);
            swapchain = VK_NULL_HANDLE;
        }
        images.clear();
        if (staging != VK_NULL_HANDLE) {
            vkDestroyBuffer(device, staging, nullptr);
            staging = VK_NULL_HANDLE;
        }
        if (staging_memory != VK_NULL_HANDLE) {
            vkFreeMemory(device, staging_memory, nullptr);
            staging_memory = VK_NULL_HANDLE;
        }
        staging_size = 0;
    }

    bool create_swapchain() {
        if (buffer_size.isEmpty() || device == VK_NULL_HANDLE) return false;
        vkDeviceWaitIdle(device);
        VkSurfaceCapabilitiesKHR caps{};
        if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &caps) != VK_SUCCESS) {
            return false;
        }
        extent = {static_cast<uint32_t>(buffer_size.width()),
                  static_cast<uint32_t>(buffer_size.height())};
        extent.width = qBound(caps.minImageExtent.width, extent.width,
                              caps.maxImageExtent.width);
        extent.height = qBound(caps.minImageExtent.height, extent.height,
                               caps.maxImageExtent.height);
        buffer_size = QSize(static_cast<int>(extent.width),
                            static_cast<int>(extent.height));

        uint32_t format_count = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &format_count, nullptr);
        std::vector<VkSurfaceFormatKHR> formats(format_count);
        vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &format_count, formats.data());
        VkSurfaceFormatKHR chosen = formats.empty() ? VkSurfaceFormatKHR{} : formats[0];
        for (const auto& f : formats) {
            if ((f.format == VK_FORMAT_B8G8R8A8_UNORM ||
                 f.format == VK_FORMAT_R8G8B8A8_UNORM) &&
                f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                chosen = f;
                break;
            }
        }
        format = chosen.format;
        rgba_order = format == VK_FORMAT_R8G8B8A8_UNORM;

        uint32_t image_count = qMax(caps.minImageCount + 1, 3u);
        if (caps.maxImageCount > 0 && image_count > caps.maxImageCount) {
            image_count = caps.maxImageCount;
        }
        VkSwapchainCreateInfoKHR info{};
        info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        info.surface = surface;
        info.minImageCount = image_count;
        info.imageFormat = chosen.format;
        info.imageColorSpace = chosen.colorSpace;
        info.imageExtent = extent;
        info.imageArrayLayers = 1;
        info.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        info.preTransform = caps.currentTransform;
        info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        info.clipped = VK_TRUE;
        const VkSwapchainKHR old_swapchain = swapchain;
        info.oldSwapchain = old_swapchain;
        VkSwapchainKHR new_swapchain = VK_NULL_HANDLE;
        if (vkCreateSwapchainKHR(device, &info, nullptr, &new_swapchain) != VK_SUCCESS) {
            return false;
        }
        if (old_swapchain != VK_NULL_HANDLE) {
            vkDestroySwapchainKHR(device, old_swapchain, nullptr);
        }
        swapchain = new_swapchain;
        uint32_t count = 0;
        vkGetSwapchainImagesKHR(device, swapchain, &count, nullptr);
        images.resize(count);
        vkGetSwapchainImagesKHR(device, swapchain, &count, images.data());

        if (staging != VK_NULL_HANDLE) {
            vkDestroyBuffer(device, staging, nullptr);
            staging = VK_NULL_HANDLE;
        }
        if (staging_memory != VK_NULL_HANDLE) {
            vkFreeMemory(device, staging_memory, nullptr);
            staging_memory = VK_NULL_HANDLE;
        }
        staging_size = static_cast<VkDeviceSize>(extent.width) * extent.height * 4;
        VkBufferCreateInfo buffer_info{};
        buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        buffer_info.size = staging_size;
        buffer_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        if (vkCreateBuffer(device, &buffer_info, nullptr, &staging) != VK_SUCCESS) {
            return false;
        }
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(device, staging, &req);
        const uint32_t type = find_memory_type(physical, req.memoryTypeBits,
                                               VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                                   VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        if (type == UINT32_MAX) return false;
        VkMemoryAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc.allocationSize = req.size;
        alloc.memoryTypeIndex = type;
        if (vkAllocateMemory(device, &alloc, nullptr, &staging_memory) != VK_SUCCESS) {
            return false;
        }
        vkBindBufferMemory(device, staging, staging_memory, 0);
        return true;
    }

    bool present() {
        if (swapchain == VK_NULL_HANDLE || images.empty() || logical_size.isEmpty()) {
            return false;
        }
        QImage image = render_backdrop_image(
            logical_size, QSize(static_cast<int>(extent.width),
                                static_cast<int>(extent.height)));
        if (rgba_order) {
            image = image.convertToFormat(QImage::Format_RGBA8888);
        } else {
            image = image.convertToFormat(QImage::Format_RGB32);
        }
        void* mapped = nullptr;
        if (vkMapMemory(device, staging_memory, 0, staging_size, 0, &mapped) != VK_SUCCESS) {
            return false;
        }
        const int row_bytes = static_cast<int>(extent.width) * 4;
        for (uint32_t y = 0; y < extent.height; ++y) {
            std::memcpy(static_cast<char*>(mapped) + static_cast<VkDeviceSize>(y) * row_bytes,
                        image.constScanLine(static_cast<int>(y)), row_bytes);
        }
        vkUnmapMemory(device, staging_memory);

        uint32_t index = 0;
        VkResult result = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, acquire,
                                                VK_NULL_HANDLE, &index);
        if (result == VK_ERROR_OUT_OF_DATE_KHR) return false;
        if (result != VK_SUCCESS) return false;

        vkResetCommandBuffer(command_buffer, 0);
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(command_buffer, &begin);

        VkImageMemoryBarrier2 barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = images[index];
        barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        barrier.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        VkDependencyInfo dependency{};
        dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        dependency.imageMemoryBarrierCount = 1;
        dependency.pImageMemoryBarriers = &barrier;
        vkCmdPipelineBarrier2(command_buffer, &dependency);

        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        region.imageExtent = {extent.width, extent.height, 1};
        vkCmdCopyBufferToImage(command_buffer, staging, images[index],
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

        barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        barrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT;
        barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = 0;
        vkCmdPipelineBarrier2(command_buffer, &dependency);
        vkEndCommandBuffer(command_buffer);

        VkCommandBufferSubmitInfo command_info{};
        command_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
        command_info.commandBuffer = command_buffer;
        VkSemaphoreSubmitInfo wait_info{};
        wait_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
        wait_info.semaphore = acquire;
        wait_info.stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        VkSemaphoreSubmitInfo signal_info{};
        signal_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
        signal_info.semaphore = render_done;
        signal_info.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        VkSubmitInfo2 submit{};
        submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
        submit.commandBufferInfoCount = 1;
        submit.pCommandBufferInfos = &command_info;
        submit.waitSemaphoreInfoCount = 1;
        submit.pWaitSemaphoreInfos = &wait_info;
        submit.signalSemaphoreInfoCount = 1;
        submit.pSignalSemaphoreInfos = &signal_info;
        if (vkQueueSubmit2(queue, 1, &submit, fence) != VK_SUCCESS) return false;
        vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);
        vkResetFences(device, 1, &fence);

        VkPresentInfoKHR present_info{};
        present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        present_info.waitSemaphoreCount = 1;
        present_info.pWaitSemaphores = &render_done;
        present_info.swapchainCount = 1;
        present_info.pSwapchains = &swapchain;
        present_info.pImageIndices = &index;
        result = vkQueuePresentKHR(queue, &present_info);
        return result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR;
    }

    void sync() {
        sync_pending = false;
        if (!attached || !host || !host->isVisible()) return;
        wl_surface* old_parent = parent;
        if (!ensure_native_surface()) return;
        const bool parent_changed = old_parent != parent;
        QWidget* top = host->window();
        const QPoint new_position = host->mapTo(top, QPoint(0, 0));
        const QSize new_size = host->size();
        if (new_size.isEmpty()) return;
        const int fallback_scale = qMax(1, qRound(window->devicePixelRatio()));
        if (scale120 == 0) {
            scale120 = static_cast<uint32_t>(fallback_scale * 120);
        }
        const bool use_fractional = viewport != nullptr && fractional != nullptr;
        const uint32_t effective120 =
            use_fractional ? scale120 : static_cast<uint32_t>(fallback_scale * 120);
        const QSize new_buffer(
            qMax(1, qRound(new_size.width() * effective120 / 120.0)),
            qMax(1, qRound(new_size.height() * effective120 / 120.0)));
        const bool geometry_changed = parent_changed || new_position != position ||
                                      new_size != logical_size ||
                                      new_buffer != buffer_size || fallback_scale != scale;
        position = new_position;
        logical_size = new_size;
        scale = fallback_scale;
        buffer_size = new_buffer;
        if (child) {
            if (use_fractional) {
                // fractional-scale-v1：buffer scale 必须保持 1，
                // 逻辑尺寸由 wp_viewport destination 指定。
                wl_surface_set_buffer_scale(child, 1);
                if (viewport) {
                    wp_viewport_set_destination(viewport, new_size.width(),
                                                new_size.height());
                }
            } else {
                wl_surface_set_buffer_scale(child, fallback_scale);
                if (viewport) wp_viewport_set_destination(viewport, -1, -1);
            }
            // 子表面不裁剪到父区域；背景本身是完整不透明矩形。
            wl_region* opaque = wl_compositor_create_region(compositor);
            wl_region_add(opaque, 0, 0, new_size.width(), new_size.height());
            wl_surface_set_opaque_region(child, opaque);
            wl_region_destroy(opaque);
            if (subsurface) wl_subsurface_set_position(subsurface, position.x(),
                                                       position.y());
        }
        if (geometry_changed) {
            if (!create_swapchain()) return;
            dirty = true;
        }
        if (dirty) {
            if (present()) {
                dirty = false;
                request_frame();
            } else if (create_swapchain()) {
                // acquire/present 报告 OUT_OF_DATE 时，重建后立即重试一次。
                if (present()) {
                    dirty = false;
                    request_frame();
                }
            }
        }
    }

    void on_preferred_scale(uint32_t value) {
        if (value == 0 || value == scale120) return;
        scale120 = value;
        dirty = true;
        request_sync();
    }

    void request_frame() {
        if (!child || frame_callback) return;
        frame_callback = wl_surface_frame(child);
        static const wl_callback_listener listener{
            [](void* data, wl_callback* callback, uint32_t) {
                auto* self = static_cast<Impl*>(data);
                if (self->frame_callback == callback) self->frame_callback = nullptr;
                wl_callback_destroy(callback);
                if (self->dirty) self->request_sync();
            }};
        wl_callback_add_listener(frame_callback, &listener, this);
    }

    void request_sync() {
        if (sync_pending || !owner) return;
        sync_pending = true;
        QTimer::singleShot(0, owner, [this] { sync(); });
    }

    void mark_dirty() {
        dirty = true;
        request_sync();
    }

    void surface_about_to_destroy() {
        // Qt Wayland 可能因输出迁移重建 wl_surface；必须先释放引用它的
        // VkSurface/swapchain，不能只比较 winId 指针（地址可能复用）。
        if (device != VK_NULL_HANDLE) vkDeviceWaitIdle(device);
        destroy_swapchain();
        destroy_native_surface();
        parent = nullptr;
        buffer_size = QSize();
        dirty = true;
    }

    void surface_created() {
        dirty = true;
        request_sync();
    }

    void cleanup() {
        if (device != VK_NULL_HANDLE) vkDeviceWaitIdle(device);
        destroy_swapchain();
        if (device != VK_NULL_HANDLE) {
            if (fence) vkDestroyFence(device, fence, nullptr);
            if (acquire) vkDestroySemaphore(device, acquire, nullptr);
            if (render_done) vkDestroySemaphore(device, render_done, nullptr);
            if (command_pool) vkDestroyCommandPool(device, command_pool, nullptr);
            vkDestroyDevice(device, nullptr);
            device = VK_NULL_HANDLE;
        }
        if (instance != VK_NULL_HANDLE) {
            if (surface != VK_NULL_HANDLE) {
                vkDestroySurfaceKHR(instance, surface, nullptr);
                surface = VK_NULL_HANDLE;
            }
            vkDestroyInstance(instance, nullptr);
            instance = VK_NULL_HANDLE;
        }
        destroy_native_surface();
        if (registry) {
            wl_registry_destroy(registry);
            registry = nullptr;
        }
    }
};

WaylandVulkanBackdrop::WaylandVulkanBackdrop(QWidget* host, QObject* parent)
    : QObject(parent), impl_(std::make_unique<Impl>()) {
    impl_->host = host;
    impl_->owner = this;
    connect(&Theme::instance(), &Theme::changed, this, [this] { impl_->mark_dirty(); });
}

WaylandVulkanBackdrop::~WaylandVulkanBackdrop() {
    detach();
}

bool WaylandVulkanBackdrop::available() {
    if (QGuiApplication::platformName() != QLatin1String("wayland")) return false;
    if (!qApp->nativeInterface<QNativeInterface::QWaylandApplication>()) return false;
    QLibrary lib(QStringLiteral("vulkan"), QStringLiteral("1"));
    return lib.load() && lib.resolve("vkCreateInstance") != nullptr;
}

bool WaylandVulkanBackdrop::attach() {
    if (impl_->attached) return true;
    if (!impl_->host) return false;
    if (!impl_->init_wayland()) return false;
    if (!impl_->ensure_native_surface()) return false;
    if (!impl_->init_vulkan()) {
        impl_->cleanup();
        return false;
    }
    impl_->attached = true;
    impl_->host->installEventFilter(this);
    if (impl_->window) impl_->window->installEventFilter(this);
    impl_->logical_size = QSize();
    impl_->request_sync();
    return true;
}

void WaylandVulkanBackdrop::detach() {
    if (!impl_) return;
    if (impl_->host) impl_->host->removeEventFilter(this);
    if (impl_->window) impl_->window->removeEventFilter(this);
    impl_->attached = false;
    impl_->cleanup();
}

bool WaylandVulkanBackdrop::eventFilter(QObject* watched, QEvent* event) {
    if (!impl_->attached) return QObject::eventFilter(watched, event);
    if (watched == impl_->window && event->type() == QEvent::PlatformSurface) {
        const auto* surface_event = static_cast<QPlatformSurfaceEvent*>(event);
        if (surface_event->surfaceEventType() ==
            QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed) {
            impl_->surface_about_to_destroy();
        } else {
            impl_->surface_created();
        }
        return QObject::eventFilter(watched, event);
    }
    switch (event->type()) {
        case QEvent::Resize:
        case QEvent::Move:
        case QEvent::DevicePixelRatioChange:
            impl_->request_sync();
            break;
        case QEvent::Show:
        case QEvent::Expose:
            impl_->mark_dirty();
            break;
        default:
            break;
    }
    return QObject::eventFilter(watched, event);
}
