#include "qimen/utf8.h"

namespace qimen::utf8 {

namespace {

constexpr char32_t kReplacement = 0xFFFD;

// 返回该首字节对应的序列长度；非法返回 0。
inline std::size_t sequence_length(unsigned char b) noexcept {
    if (b < 0x80) return 1;
    if ((b & 0xE0) == 0xC0) return 2;
    if ((b & 0xF0) == 0xE0) return 3;
    if ((b & 0xF8) == 0xF0) return 4;
    return 0;
}

inline bool is_continuation(unsigned char b) noexcept { return (b & 0xC0) == 0x80; }

}  // namespace

Decoded decode_at(std::string_view s, std::size_t pos) noexcept {
    if (pos >= s.size()) return {};

    const auto b0 = static_cast<unsigned char>(s[pos]);
    const auto len = sequence_length(b0);
    if (len == 0 || pos + len > s.size()) {
        return {kReplacement, 1, false};
    }

    char32_t cp = 0;
    switch (len) {
        case 1:
            cp = b0;
            break;
        case 2:
            cp = b0 & 0x1F;
            break;
        case 3:
            cp = b0 & 0x0F;
            break;
        case 4:
            cp = b0 & 0x07;
            break;
        default:
            return {kReplacement, 1, false};
    }

    for (std::size_t i = 1; i < len; ++i) {
        const auto b = static_cast<unsigned char>(s[pos + i]);
        if (!is_continuation(b)) return {kReplacement, 1, false};
        cp = (cp << 6) | (b & 0x3F);
    }

    // 过长编码、代理区、超出 Unicode 范围：严格拒绝。
    if ((len == 2 && cp < 0x80) || (len == 3 && cp < 0x800) ||
        (len == 4 && cp < 0x10000) || (cp >= 0xD800 && cp <= 0xDFFF) ||
        cp > 0x10FFFF) {
        return {kReplacement, 1, false};
    }

    return {cp, len, true};
}

std::size_t count(std::string_view s) noexcept {
    std::size_t n = 0;
    std::size_t i = 0;
    while (i < s.size()) {
        const auto d = decode_at(s, i);
        i += d.length == 0 ? 1 : d.length;
        ++n;
    }
    return n;
}

char32_t at(std::string_view s, std::size_t index) noexcept {
    std::size_t i = 0;
    std::size_t n = 0;
    while (i < s.size()) {
        const auto d = decode_at(s, i);
        if (n == index) return d.cp;
        i += d.length == 0 ? 1 : d.length;
        ++n;
    }
    return U'\0';
}

char32_t first_cp(std::string_view s) noexcept {
    if (s.empty()) return U'\0';
    return decode_at(s, 0).cp;
}

std::string first(std::string_view s) { return slice(s, 0, 1); }

std::string at_str(std::string_view s, std::size_t index) { return slice(s, index, 1); }

std::string slice(std::string_view s, std::size_t pos, std::size_t n) {
    if (n == 0 || s.empty()) return {};

    std::size_t i = 0;
    std::size_t cp_index = 0;

    // 定位起始字节
    while (i < s.size() && cp_index < pos) {
        const auto d = decode_at(s, i);
        i += d.length == 0 ? 1 : d.length;
        ++cp_index;
    }
    if (cp_index < pos) return {};

    const std::size_t begin = i;
    std::size_t taken = 0;
    while (i < s.size() && taken < n) {
        const auto d = decode_at(s, i);
        i += d.length == 0 ? 1 : d.length;
        ++taken;
    }

    return std::string(s.substr(begin, i - begin));
}

void append_cp(std::string& out, char32_t cp) {
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0x10FFFF) {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        append_cp(out, kReplacement);
    }
}

std::string from_cp(char32_t cp) {
    std::string out;
    append_cp(out, cp);
    return out;
}

bool is_valid(std::string_view s) noexcept {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto d = decode_at(s, i);
        if (!d.valid) return false;
        i += d.length == 0 ? 1 : d.length;
    }
    return true;
}

}  // namespace qimen::utf8
