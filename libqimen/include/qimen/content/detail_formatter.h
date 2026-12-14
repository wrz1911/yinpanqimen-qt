// 阴盘奇门遁甲 · libqimen
// 详解正文排版（DetailFormatter）
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace qimen::content {

struct DetailSpan {
    std::string text;
    bool bold = false;
};

enum class DetailBlockKind { Paragraph, Numbered, Gap };

struct DetailBlock {
    DetailBlockKind kind = DetailBlockKind::Paragraph;
    std::vector<DetailSpan> spans;  // Paragraph
    bool indent = true;             // Paragraph
    std::string number;             // Numbered
    std::string title;              // Numbered
    std::string description;        // Numbered
    double height = 6.0;            // Gap

    std::string text() const;
};

inline constexpr double kDetailGapHeight = 6.0;

std::vector<DetailBlock> format_detail(std::string_view text);
std::string detail_to_plain(const std::vector<DetailBlock>& blocks);

}  // namespace qimen::content
