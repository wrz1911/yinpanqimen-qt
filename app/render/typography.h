#pragma once

#include <QColor>

#include "native_document.h"
#include "theme.h"

// 弹窗/详情页的统一排版语义。字号/间距集中在这里，避免每个对话框各写一套。
namespace ui_text {

inline UiRun run(const QString& text, const QColor& color = {}, int px = 0, bool bold = false,
                 const QString& link = {}) {
    UiRun value;
    value.text = text;
    value.color = color;
    value.font_px = px;
    value.bold = bold;
    value.link = link;
    return value;
}

inline void add_gap(UiDocument& document, qreal height) {
    UiBlock block;
    block.spacing_after = height;
    document.blocks.append(block);
}

// 页面主标题：宋体/金色，22px。
inline void add_title(UiDocument& document, const QString& text, int px = 22) {
    UiBlock block;
    block.spacing_after = 4;
    block.runs.append(run(text, Theme::instance().gold(), px, true));
    document.blocks.append(block);
}

// 标题下的说明行：次要色，12px。
inline void add_subtitle(UiDocument& document, const QString& text) {
    UiBlock block;
    block.spacing_after = 14;
    block.runs.append(run(text, Theme::instance().textSecondary(), 12));
    document.blocks.append(block);
}

// 小节标题：16px 主题色，带前后间距。
inline void add_heading(UiDocument& document, const QString& text, int px = 16,
                        const QColor& color = {}) {
    UiBlock block;
    block.spacing_before = 18;
    block.spacing_after = 6;
    block.runs.append(run(text, color.isValid() ? color : Theme::instance().theme(), px, true));
    document.blocks.append(block);
}

// 正文：14px，段后 8px。
inline void add_body(UiDocument& document, const QString& text, int px = 14,
                     qreal after = 8) {
    UiBlock block;
    block.spacing_after = after;
    block.runs.append(run(text, Theme::instance().textPrimary(), px));
    document.blocks.append(block);
}

// 引用/口诀：次要色 + 左缩进，和正文区分。
inline void add_quote(UiDocument& document, const QString& text, int px = 14) {
    UiBlock block;
    block.spacing_after = 10;
    block.indent = 16;
    block.runs.append(run(text, Theme::instance().textSecondary(), px));
    document.blocks.append(block);
}

// 注释：小字次要色。
inline void add_note(UiDocument& document, const QString& text) {
    UiBlock block;
    block.spacing_after = 6;
    block.runs.append(run(text, Theme::instance().textTertiary(), 12));
    document.blocks.append(block);
}

// 列表项：正文缩进，适合帮助/说明。
inline void add_bullet(UiDocument& document, const QString& text, int px = 14) {
    UiBlock block;
    block.spacing_after = 4;
    block.indent = 14;
    block.runs.append(run(QStringLiteral("·  ") + text,
                          Theme::instance().textPrimary(), px));
    document.blocks.append(block);
}

}  // namespace ui_text
