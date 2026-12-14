// 阴盘奇门遁甲 · libqimen
// C++26 静态反射（实验特性）的可选工具。
//
// GCC 16+：-std=c++26 -freflection 时启用；
// Clang 23 / MSVC 14.50：尚无 P2996 支持，回退为空结果。
// 调用方只应在诊断/日志中使用，不依赖它做业务逻辑。
#pragma once

#include <string_view>

#if defined(QIMEN_HAS_REFLECTION) && QIMEN_HAS_REFLECTION
#include <meta>

namespace qimen::reflect {

/// 类型的显示名（编译期）。
template <typename T>
consteval std::string_view type_name() {
    return std::meta::display_string_of(^^T);
}

/// 枚举值的标识符（编译期）；不是枚举值或反射不可用时返回空。
template <typename E>
consteval std::string_view enum_name(E value) {
    for (auto member : std::meta::enumerators_of(^^E)) {
        if (std::meta::extract<E>(member) == value) {
            return std::meta::identifier_of(member);
        }
    }
    return {};
}

}  // namespace qimen::reflect

#else

namespace qimen::reflect {

template <typename T>
constexpr std::string_view type_name() {
    return {};
}

template <typename E>
constexpr std::string_view enum_name(E) {
    return {};
}

}  // namespace qimen::reflect

#endif
