#include "tyme/internal/cache.h"

namespace tyme::detail {

CalendarCache &calendar_cache() {
    thread_local CalendarCache cache;
    return cache;
}

}  // namespace tyme::detail
