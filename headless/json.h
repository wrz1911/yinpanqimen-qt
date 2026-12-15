// 阴盘奇门遁甲 · 无头调试输出的最小 JSON 值模型（纯 C++，无 Qt）
#pragma once

#include <cstddef>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace qimen::headless::json {

class Json {
public:
    using Array = std::vector<Json>;
    using Object = std::vector<std::pair<std::string, Json>>;

    Json();
    Json(std::nullptr_t);
    Json(bool value);
    Json(int value);
    Json(long long value);
    Json(const char* value);
    Json(const std::string& value);
    Json(std::string&& value);
    Json(std::string_view value);
    Json(Array value);
    Json(Object value);

    static Json array();
    static Json object();

    Json& set(std::string_view key, Json value);
    Json& push(Json value);

    std::string dump(bool pretty = true) const;

private:
    using Value = std::variant<std::monostate, bool, long long, std::string, Array, Object>;
    Value value_;

    void write(std::string& out, bool pretty, int depth) const;
};

inline Json array(std::initializer_list<Json> items) {
    Json result = Json::array();
    for (const auto& item : items) result.push(item);
    return result;
}

inline Json object(std::initializer_list<std::pair<std::string, Json>> items) {
    Json result = Json::object();
    for (const auto& [key, value] : items) result.set(key, value);
    return result;
}

}  // namespace qimen::headless::json
