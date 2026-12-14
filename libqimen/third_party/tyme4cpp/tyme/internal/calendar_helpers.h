#pragma once

// 历法表索引与缓存键；只在内部翻译单元使用，不进入公共头。
#include <cstddef>
#include "tyme/calendar_tables.h"

namespace tyme {

inline constexpr int term_key(int year, int index) { return year * 24 + index; }
inline constexpr int date_key(int year, int month, int day) {
    return year * 10000 + month * 100 + day;
}
inline constexpr int lunar_month_key(int year, int month, bool leap) {
    return year * 32 + (month - 1) * 2 + (leap ? 1 : 0);
}

inline constexpr bool table_year(int year) {
#ifdef TYME_DISABLE_TABLES
    (void)year;
    return false;
#else
    return year >= calendar_table::kFirstYear && year <= calendar_table::kLastYear;
#endif
}

inline constexpr std::size_t table_row(int year) {
    return static_cast<std::size_t>(year - calendar_table::kFirstYear);
}

}  // namespace tyme
