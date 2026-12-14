// 阴盘奇门遁甲 · libqimen
// 不依赖 locale 的格式化工具
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace qimen::format {

/// 两位补零（00–99）；超出范围原样输出。
std::string pad2(int value);

/// 拼接字符串；empty 表示无值时的占位符。
std::string join(const std::vector<std::string>& parts, std::string_view sep);

/// 去掉首尾空白。
std::string trim(std::string_view s);

}  // namespace qimen::format
