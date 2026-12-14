#pragma once

#include <QColor>
#include <QString>
#include <QVector>

// 纯 C++ 文档模型：NativeTextView 与 MingLiView 共用的最小样式文本单元。
// 只描述“显示什么”，不描述布局位置；颜色/字体来自 Theme 或调用方。
struct UiRun {
    QString text;
    QColor color;
    bool bold = false;
    bool underline = false;
    QString link;
    int font_px = 0;
};

struct UiBlock {
    QVector<UiRun> runs;
    qreal spacing_before = 0;
    qreal spacing_after = 0;
    int indent = 0;  // 左缩进（像素）；单元格内也用它表示层级
};

struct UiDocument {
    QVector<UiBlock> blocks;  // 按顺序垂直排列的段落
};
