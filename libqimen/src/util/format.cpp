#include "qimen/format.h"

#include <cctype>
#include <format>

#include "qimen/utf8.h"

namespace qimen::format {

std::string pad2(int value) {
    if (value < 0 || value > 99) return std::to_string(value);
    return std::format("{:02}", value);
}

std::string join(const std::vector<std::string>& parts, std::string_view sep) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) out.append(sep);
        out += parts[i];
    }
    return out;
}

std::string trim(std::string_view s) {
    std::size_t begin = 0;
    std::size_t end = s.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(s[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return std::string(s.substr(begin, end - begin));
}

std::string strip_markup(std::string_view html) {
    std::string out;
    bool in_tag = false;
    std::size_t i = 0;
    while (i < html.size()) {
        const auto d = utf8::decode_at(html, i);
        const auto len = d.length == 0 ? 1 : d.length;
        if (d.cp == U'<') {
            in_tag = true;
        } else if (d.cp == U'>') {
            in_tag = false;
        } else if (!in_tag) {
            // 只过滤 ASCII 空白；中文全角空格（U+3000）也过滤。
            const bool ascii_space = d.cp <= 0x7F &&
                                     std::isspace(static_cast<unsigned char>(d.cp)) != 0;
            if (!ascii_space && d.cp != 0x3000) {
                out.append(html.substr(i, len));
            }
        }
        i += len;
    }
    return out;
}

}  // namespace qimen::format
