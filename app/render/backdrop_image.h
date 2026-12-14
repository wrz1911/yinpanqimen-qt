// 盘面背景图像：SoftwareBackdrop 与原生 Vulkan 背景共用。
#pragma once

#include <QImage>
#include <QSize>

// logical_size：逻辑像素尺寸；scale：缓冲区整数缩放（DPR 取整）。
QImage render_backdrop_image(const QSize& logical_size, int scale);
