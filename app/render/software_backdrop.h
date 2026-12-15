// 阴盘奇门遁甲 · 软件背景
// 用 QPainter 绘制盘面底色与轻暗角；不依赖 RHI/合成器，
// Wayland 与离屏截图视觉一致。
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
    qreal cache_dpr_ = 0.0;
    bool paint_enabled_ = true;
};
