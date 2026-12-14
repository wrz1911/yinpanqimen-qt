// 阴盘奇门遁甲 · 软件背景
// 用 QPainter 复刻 backdrop.frag 的盘面底色与轻暗角；不依赖 RHI/合成器，
// Wayland、X11 与离屏截图视觉一致。
#pragma once

#include <QPixmap>
#include <QWidget>

class SoftwareBackdrop : public QWidget {
public:
    explicit SoftwareBackdrop(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void rebuild();

    QPixmap cache_;
};
