// 原生 Wayland/Vulkan 盘面背景
//
// 绕过 QRhiWidget：在 Qt 顶层 wl_surface 下创建 wl_subsurface(place_below)，
// 用 Vulkan swapchain 呈现 QPainter 生成的静态主题渐变。
#pragma once

#include <QObject>

#include <memory>

class QWidget;

class WaylandVulkanBackdrop : public QObject {
    Q_OBJECT
public:
    explicit WaylandVulkanBackdrop(QWidget* host, QObject* parent = nullptr);
    ~WaylandVulkanBackdrop() override;

    static bool available();
    bool attach();
    void detach();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
