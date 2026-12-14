#include "tyme/core/core.h"

#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace tyme {

    void AbstractCulture::validate_range(const int value, const int min, const int max, const std::string& field) {
        if (value < min || value > max) {
            throw std::invalid_argument("illegal " + field + ": " + std::to_string(value));
        }
    }

    int AbstractCulture::floor_div(const int x, const int y) {
        int r = x / y;
        if ((x ^ y) < 0 && x % y != 0) {
            r--;
        }
        return r;
    }

    bool AbstractCulture::equals(const Culture *o) const {
        return o && o->to_string() == to_string();
    }

    std::string AbstractCulture::get_name() const {
        return "";
    }

    std::string AbstractCulture::to_string() const {
        return get_name();
    }

    int AbstractCulture::index_of(const int index, const int size) {
        const int i = index % size;
        return i < 0 ? i + size : i;
    }

    int YearUnit::get_year() const {
        return year;
    }

    std::int64_t YearUnit::get_compare_index() const {
        return year * 10000L;
    }

    int MonthUnit::get_month() const {
        return month;
    }

    std::int64_t MonthUnit::get_compare_index() const {
        return YearUnit::get_compare_index() + (month > 0 ? month * 2LL : -month * 2LL + 1) * 100;
    }

    int DayUnit::get_day() const {
        return day;
    }

    std::int64_t DayUnit::get_compare_index() const {
        return MonthUnit::get_compare_index() + day;
    }

    const std::array<std::string_view, 6> WeekUnit::NAMES = {
        "第一周", "第二周", "第三周", "第四周", "第五周", "第六周"
    };

    int WeekUnit::get_index() const {
        return index;
    }

    int WeekUnit::get_start() const {
        return start;
    }

    void WeekUnit::validate(const int index, const int start) {
        validate_range(index, 0, 5, "week index");
        validate_range(start, 0, 6, "week start");
    }

    int SecondUnit::get_hour() const {
        return hour;
    }

    int SecondUnit::get_minute() const {
        return minute;
    }

    int SecondUnit::get_second() const {
        return second;
    }

    int SecondUnit::get_seconds_in_day() const {
        return hour * 3600 + minute * 60 + second;
    }

    std::int64_t SecondUnit::get_compare_index() const {
        return DayUnit::get_compare_index() * 86400LL + get_seconds_in_day();
    }

    void SecondUnit::validate(const int hour, const int minute, const int second) {
        validate_range(hour, 0, 23, "hour");
        validate_range(minute, 0, 59, "minute");
        validate_range(second, 0, 59, "second");
    }

    int LoopTyme::get_index() const {
        return index;
    }

    int LoopTyme::get_size() const {
        return static_cast<int>(names.size());
    }

    std::string_view LoopTyme::get_name_view() const {
        return names[index];
    }

    std::string LoopTyme::get_name() const {
        return std::string(get_name_view());
    }

    int LoopTyme::index_of(std::string_view name) const {
        for (int i = 0, j = get_size(); i < j; i++) {
            if (std::string_view(name) == names[i]) {
                return i;
            }
        }
        throw std::invalid_argument("illegal name: " + std::string(name));
    }

    int LoopTyme::index_of(const int i) const {
        return AbstractCulture::index_of(i, get_size());
    }

    int LoopTyme::next_index(const int n) const {
        return index_of(index + n);
    }

    int LoopTyme::steps_to(const int target_index) const {
        return index_of(target_index - index);
    }

    int LoopTyme::steps_back_to(const int target_index) const {
        const int n = get_size();
        return -((index - target_index + n) % n);
    }

    int LoopTyme::steps_close_to(const int target_index) const {
        const int d1 = steps_to(target_index);
        const int d2 = steps_back_to(target_index);
        return d1 <= std::abs(d2) ? d1 : d2;
    }

}  // namespace tyme
