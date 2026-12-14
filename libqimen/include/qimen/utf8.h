// 阴盘奇门遁甲 · libqimen
// UTF-8 码点工具
//
// 历史实现按 UTF-16 代码单元索引，汉字恰好是一个 char；
// C++ 的 std::string 按字节索引，直接 s[0]/substr(0,1) 会把汉字切坏。
// 所有“第几个字”“首字”“前两个字”一律走本文件。
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace qimen::utf8 {

/// 解码结果。
struct Decoded {
    char32_t cp = 0;  ///< Unicode 码点
    std::size_t length = 0;  ///< 该码点在 UTF-8 中占用的字节数
    bool valid = false;  ///< 是否合法 UTF-8
};

/// 从 s[pos] 开始解码一个码点。非法字节返回 U+FFFD、length=1、valid=false。
Decoded decode_at(std::string_view s, std::size_t pos) noexcept;

/// 码点数量。
std::size_t count(std::string_view s) noexcept;

/// 第 index 个码点；越界返回 U'\0'。
char32_t at(std::string_view s, std::size_t index) noexcept;

/// 首个码点；空串返回 U'\0'。
char32_t first_cp(std::string_view s) noexcept;

/// 首个码点的 UTF-8 子串；空串返回空串。
std::string first(std::string_view s);

/// 第 index 个码点的 UTF-8 子串；越界返回空串。
std::string at_str(std::string_view s, std::size_t index);

/// 从第 pos 个码点起取 n 个码点（默认 1 个）；越界部分自动截断。
std::string slice(std::string_view s, std::size_t pos, std::size_t n = 1);

/// 码点编码为 UTF-8。
std::string from_cp(char32_t cp);

/// 追加一个码点。
void append_cp(std::string& out, char32_t cp);

/// 是否是合法的 UTF-8（严格校验）。
bool is_valid(std::string_view s) noexcept;

/// 截取前 n 个码点。
inline std::string prefix(std::string_view s, std::size_t n) { return slice(s, 0, n); }

}  // namespace qimen::utf8
