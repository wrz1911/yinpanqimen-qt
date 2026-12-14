// 阴盘奇门遁甲 · libqimen
// 详解正文排版（DetailFormatter）
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace qimen::content {

struct DetailSpan {
    std::string text;  ///< 文本
    bool bold = false;  ///< 是否加粗
};

enum class DetailBlockKind {
    Paragraph,  ///< 普通段落
    Numbered,   ///< 编号段落
    Gap,        ///< 空行/间隔
};

struct DetailBlock {
    DetailBlockKind kind = DetailBlockKind::Paragraph;  ///< 内容类型
    std::vector<DetailSpan> spans;  // Paragraph
    bool indent = true;             // Paragraph
    std::string number;             // Numbered
    std::string title;              // Numbered
    std::string description;        // Numbered
    double height = 6.0;            // Gap

    std::string text() const;
};

inline constexpr double kDetailGapHeight = 6.0;

/// 把详解正文排版为结构化块（段落/编号/间隔）。
std::vector<DetailBlock> format_detail(std::string_view text);
/// 把结构化块还原为纯文本，用于复制/导出。
std::string detail_to_plain(const std::vector<DetailBlock>& blocks);

}  // namespace qimen::content
