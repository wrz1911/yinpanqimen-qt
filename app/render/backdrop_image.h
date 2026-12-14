// 盘面背景图像：SoftwareBackdrop 与原生 Vulkan 背景共用。
#pragma once

#include <QImage>
#include <QSize>

// logical_size：逻辑像素尺寸；scale：缓冲区整数缩放（DPR 取整）。
QImage render_backdrop_image(const QSize& logical_size, int scale);

// 分数缩放：pixel_size 为实际 swapchain 像素尺寸，QPainter 按比例缩放绘制。
QImage render_backdrop_image(const QSize& logical_size, const QSize& pixel_size);
