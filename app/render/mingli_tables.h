#pragma once

#include <QString>
#include <QVector>

#include "native_document.h"
#include "qimen/model/chart_data.h"

// 单个命理单元格：内容/跨行跨列/整格链接/选中态。
struct MingLiCell {
    UiDocument content;
    int row_span = 1;
    int col_span = 1;
    QString link;      // 整格链接（流月/大运等）；内容 run 也可能另带链接
    bool selected = false;
};

// 一张命理表：rows 中每行长度应等于 columns；缺少的单元格显示为空。
struct MingLiTable {
    QString caption;           // 表上方小标题，可空
    int columns = 0;
    qreal label_ratio = 0.0;   // 0 = 无标签列，所有列等宽
    int font_px = 13;          // 基础字号；run.font_px 可覆盖
    qreal pad_x = 3.0;
    qreal pad_y = 2.0;
    QVector<QVector<MingLiCell>> rows;
};

struct MingLiTableSet {
    QVector<MingLiTable> tables;
    QVector<QString> notes;    // 表间说明文字，由 MingLiView 以次要色显示
};

// 从 ChartData 构建命理五张表；ml_* 为当前下钻选中状态（-1 表示默认）。
MingLiTableSet build_mingli_tables(const qimen::ChartData& chart, int ml_dayun, int ml_year,
                                   int ml_month, int ml_day);
