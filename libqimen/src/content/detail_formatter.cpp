#include "qimen/content/detail_formatter.h"

#include <cctype>
#include <string>
#include <string_view>
#include <vector>

#include "qimen/utf8.h"

namespace qimen::content {

namespace {

constexpr std::string_view kLabels[] = {
    "概念", "性情", "形态", "天时", "地理", "人物", "人体", "动物", "植物", "静物",
    "颜色", "方位", "疾病", "时间", "总结", "关键词", "家庭", "社会", "场所", "食物", "色彩",
    "特征", "个性", "事业求财", "景物", "五行", "经商求财", "婚姻恋爱", "文昌学业",
    "符令", "主要涵义", "天盘干", "地盘干", "数", "性格", "天文", "感觉", "物体", "地点",
    "八神", "九星", "八门", "三奇六仪", "格局", "概要", "解释", "现代生活", "经商求财含义",
    "婚姻恋爱含义", "文昌学业含义",
};

std::string trim(std::string_view s) {
    std::size_t b = 0;
    std::size_t e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return std::string(s.substr(b, e - b));
}

bool is_sentence_start(char32_t c) {
    return c == U'。' || c == U'；' || c == U'！' || c == U'？' || c == U'，' ||
           c == U'、' || c == U'\n' || c == U' ' || c == U'\t' || c == U'\r';
}

std::vector<std::string> split_lines(std::string_view text) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    std::size_t i = 0;
    while (i < text.size()) {
        if (text[i] != '\r' && text[i] != '\n') {
            ++i;
            continue;
        }
        lines.emplace_back(text.substr(start, i - start));
        const bool had_cr = text[i] == '\r';
        ++i;
        if (had_cr && i < text.size() && text[i] == '\n') ++i;
        // 连续空行：每多一个换行产生一个空段，供 DetailGap 使用。
        while (i < text.size() && (text[i] == '\r' || text[i] == '\n')) {
            lines.emplace_back();
            const bool cr = text[i] == '\r';
            ++i;
            if (cr && i < text.size() && text[i] == '\n') ++i;
        }
        start = i;
    }
    if (start < text.size()) lines.emplace_back(text.substr(start));
    return lines;
}

bool try_numbered(const std::string& line, DetailBlock& out) {
    std::size_t digits = 0;
    while (digits < line.size() && line[digits] >= '0' && line[digits] <= '9') ++digits;
    if (digits == 0) return false;
    const std::string sep = utf8::slice(line, digits, 1);
    if (sep != "、" && sep != "，") return false;
    const std::size_t rest_pos = digits + sep.size();
    if (rest_pos >= line.size()) return false;
    const std::string rest = line.substr(rest_pos);
    if (rest.empty()) return false;

    std::size_t delim = std::string::npos;
    for (std::size_t p = 0; p < rest.size();) {
        const auto d = utf8::decode_at(rest, p);
        if (d.cp == U'。' || d.cp == U'，' || std::isspace(static_cast<unsigned char>(d.cp))) {
            delim = p;
            break;
        }
        p += d.length;
    }

    out.kind = DetailBlockKind::Numbered;
    out.number = line.substr(0, digits);
    if (delim != std::string::npos && delim > 0) {
        out.title = rest.substr(0, delim);
        out.description = rest.substr(delim);
    } else {
        const std::size_t n = utf8::count(rest);
        out.title = n <= 20 ? rest : utf8::prefix(rest, 20);
        out.description = n <= 20 ? std::string() : utf8::slice(rest, 20);
    }
    return true;
}

int match_label_at(const std::string& line, std::size_t start) {
    for (std::string_view kw : kLabels) {
        const std::size_t after = start + kw.size();
        if (after >= line.size()) continue;
        if (line.compare(start, kw.size(), kw) != 0) continue;
        const std::string rest = line.substr(after);
        if (rest.rfind("：", 0) == 0 || rest.rfind(":", 0) == 0) {
            const std::string colon = rest.substr(0, 1);
            return static_cast<int>(after + colon.size());
        }
        if (rest.rfind("代表", 0) == 0) return static_cast<int>(after + std::string_view("代表").size());
        if (rest.rfind("为", 0) == 0 && utf8::count(kw) >= 2) {
            return static_cast<int>(after + std::string_view("为").size());
        }
    }
    return -1;
}

std::vector<DetailSpan> scan_labels(const std::string& line) {
    std::vector<DetailSpan> spans;
    std::size_t cursor = 0;
    std::size_t i = 0;
    while (i < line.size()) {
        if (i != 0) {
            std::size_t prev = i - 1;
            // 找前一个码点的起点（UTF-8 续字节 10xxxxxx）
            while (prev > 0 && (static_cast<unsigned char>(line[prev]) & 0xC0) == 0x80) --prev;
            const auto d = utf8::decode_at(line, prev);
            if (!is_sentence_start(d.cp)) {
                i += utf8::decode_at(line, i).length;
                continue;
            }
        }
        const int label_end = match_label_at(line, i);
        if (label_end < 0) {
            i += utf8::decode_at(line, i).length;
            continue;
        }
        if (i > cursor) spans.push_back({line.substr(cursor, i - cursor), false});
        spans.push_back({line.substr(i, static_cast<std::size_t>(label_end) - i), true});
        cursor = static_cast<std::size_t>(label_end);
        i = cursor;
    }
    if (cursor < line.size()) spans.push_back({line.substr(cursor), false});
    if (spans.empty()) spans.push_back({line, false});
    return spans;
}

}  // namespace

std::string DetailBlock::text() const {
    if (kind == DetailBlockKind::Numbered) return number + "、" + title + description;
    if (kind == DetailBlockKind::Gap) return "\n";
    std::string s;
    for (const auto& span : spans) s += span.text;
    return s;
}

std::vector<DetailBlock> format_detail(std::string_view text) {
    std::vector<DetailBlock> blocks;
    if (text.empty()) return blocks;
    for (const auto& raw : split_lines(text)) {
        const std::string line = trim(raw);
        if (line.empty()) {
            DetailBlock gap;
            gap.kind = DetailBlockKind::Gap;
            gap.height = kDetailGapHeight;
            blocks.push_back(gap);
            continue;
        }
        DetailBlock numbered;
        if (try_numbered(line, numbered)) {
            blocks.push_back(numbered);
            continue;
        }
        DetailBlock paragraph;
        paragraph.kind = DetailBlockKind::Paragraph;
        paragraph.spans = scan_labels(line);
        paragraph.indent = !(paragraph.spans.size() > 0 && paragraph.spans[0].bold);
        blocks.push_back(paragraph);
    }
    return blocks;
}

std::string detail_to_plain(const std::vector<DetailBlock>& blocks) {
    std::string s;
    for (const auto& b : blocks) s += b.text();
    return s;
}

}  // namespace qimen::content
