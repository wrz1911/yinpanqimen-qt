#pragma once

#include <QProxyStyle>

// 纯 C++ 控件外观（QProxyStyle，Fusion 基础），不依赖样式表。
//
// 控件通过动态属性参与绘制：
// - QPushButton: role="primary"（朱砂主按钮）、selected=true（选中 chip）；
// - QToolButton: flat=true（卡片标题/用户区，不画底板）；
// - QWidget 基础色/字体来自 Theme。
class NativeStyle : public QProxyStyle {
public:
    NativeStyle();

    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                       const QWidget* widget = nullptr) const override;
    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget = nullptr) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex* option,
                            QPainter* painter, const QWidget* widget = nullptr) const override;
    int pixelMetric(PixelMetric metric, const QStyleOption* option = nullptr,
                    const QWidget* widget = nullptr) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size,
                           const QWidget* widget = nullptr) const override;
};
