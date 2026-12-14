#pragma once

// tyme 内部缓存：键包含完整输入，线程本地，避免锁。
// 只缓存纯函数式结果；不是跨线程共享状态。
#include <cstddef>
#include <string>
#include <unordered_map>

#include "tyme/tyme.h"

namespace tyme::detail {

inline constexpr std::size_t kCacheLimit = 8192;

struct CalendarCache {
    std::unordered_map<int, double> term_cursory;
    std::unordered_map<int, double> term_julian;
    std::unordered_map<int, SolarTermDay> term_day;
    std::unordered_map<int, double> lunar_new_moon;
};

CalendarCache &calendar_cache();

template <typename K, typename V>
void cache_put(std::unordered_map<K, V> &cache, const K &key, const V &value) {
    if (cache.size() >= kCacheLimit) {
        cache.clear();
    }
    cache.emplace(key, value);
}

}  // namespace tyme::detail
