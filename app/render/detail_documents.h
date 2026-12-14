// 阴盘奇门遁甲 · Qt Widgets 应用
// 宫位详情与四害图例的 UiDocument 构建（纯展示，不依赖 MainWindow）。
#pragma once

#include "native_document.h"
#include "qimen/model/chart_data.h"

UiDocument build_palace_detail(const qimen::ChartData& chart, int palace);
UiDocument build_legend_document();
