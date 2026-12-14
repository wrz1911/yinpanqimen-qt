// 阴盘奇门遁甲 · 软件背景
// 用 QPainter 复刻 backdrop.frag 的盘面底色与轻暗角；不依赖 RHI/合成器，
// Wayland、X11 与离屏截图视觉一致。
#pragma once

#include <QPixmap>
#include <QWidget>

class SoftwareBackdrop : public QWidget {
public:
    explicit SoftwareBackdrop(QWidget* parent = nullptr);
    // 原生 Vulkan 背景接管时关闭软件绘制；失败回退时保持绘制。
    void setPaintEnabled(bool enabled);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void rebuild();

    QPixmap cache_;
    bool paint_enabled_ = true;
};
