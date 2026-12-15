// 阴盘奇门遁甲 · 窗口/对话框的屏幕适配（逻辑像素）
#pragma once

#include <QRect>
#include <QSize>

class QWidget;

namespace qimen::ui {

struct WindowFit {
    QSize minimum;
    QSize size;
};

// 以可用逻辑区域为准，给标题栏/面板/边框预留 24 逻辑像素宽、48 逻辑像素高。
// 返回值保证 minimum <= cap，不会出现 expandedTo() 把窗口又顶出屏幕的情况。
WindowFit fit_window_to_available(const QSize& current, const QSize& minimum,
                                  const QRect& available);

// 把期望尺寸限制在可用逻辑区域内（同样的 24/48 预留）。
QSize fit_dialog_size(const QSize& preferred, const QRect& available);
void fit_dialog_to_available(QWidget* dialog, const QSize& preferred,
                             const QRect& available);
void fit_dialog_to_screen(QWidget* dialog, const QSize& preferred);

}  // namespace qimen::ui
