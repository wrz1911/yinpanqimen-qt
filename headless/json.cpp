#include "json.h"

#include <cstdio>

namespace qimen::headless::json {

namespace {

void append_indent(std::string& out, int depth) {
    out.append(static_cast<std::size_t>(depth * 2), ' ');
}

void append_string(std::string& out, std::string_view text) {
    out.push_back('"');
    for (const unsigned char ch : text) {
        switch (ch) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (ch < 0x20) {
                    char buffer[8];
                    std::snprintf(buffer, sizeof(buffer), "\\u%04x", ch);
                    out += buffer;
                } else {
                    out.push_back(static_cast<char>(ch));
                }
                break;
        }
    }
    out.push_back('"');
}

}  // namespace

Json::Json() : value_(std::monostate{}) {}
Json::Json(std::nullptr_t) : value_(std::monostate{}) {}
Json::Json(bool value) : value_(value) {}
Json::Json(int value) : value_(static_cast<long long>(value)) {}
Json::Json(long long value) : value_(value) {}
Json::Json(const char* value) : value_(std::string(value)) {}
Json::Json(const std::string& value) : value_(value) {}
Json::Json(std::string&& value) : value_(std::move(value)) {}
Json::Json(std::string_view value) : value_(std::string(value)) {}
Json::Json(Array value) : value_(std::move(value)) {}
Json::Json(Object value) : value_(std::move(value)) {}

Json Json::array() {
    return Json(Array{});
}

Json Json::object() {
    return Json(Object{});
}

Json& Json::set(std::string_view key, Json value) {
    if (!std::holds_alternative<Object>(value_)) value_ = Object{};
    auto& object = std::get<Object>(value_);
    for (auto& [existing_key, existing_value] : object) {
        if (existing_key == key) {
            existing_value = std::move(value);
            return *this;
        }
    }
    object.emplace_back(std::string(key), std::move(value));
    return *this;
}

Json& Json::push(Json value) {
    if (!std::holds_alternative<Array>(value_)) value_ = Array{};
    std::get<Array>(value_).push_back(std::move(value));
    return *this;
}

std::string Json::dump(bool pretty) const {
    std::string out;
    write(out, pretty, 0);
    return out;
}

void Json::write(std::string& out, bool pretty, int depth) const {
    if (std::holds_alternative<std::monostate>(value_)) {
        out += "null";
    } else if (const auto* value = std::get_if<bool>(&value_)) {
        out += *value ? "true" : "false";
    } else if (const auto* value = std::get_if<long long>(&value_)) {
        out += std::to_string(*value);
    } else if (const auto* value = std::get_if<std::string>(&value_)) {
        append_string(out, *value);
    } else if (const auto* value = std::get_if<Array>(&value_)) {
        if (value->empty()) {
            out += "[]";
            return;
        }
        out.push_back('[');
        if (pretty) out.push_back('\n');
        for (std::size_t i = 0; i < value->size(); ++i) {
            if (pretty) append_indent(out, depth + 1);
            (*value)[i].write(out, pretty, depth + 1);
            if (i + 1 != value->size()) out.push_back(',');
            if (pretty) out.push_back('\n');
        }
        if (pretty) append_indent(out, depth);
        out.push_back(']');
    } else if (const auto* value = std::get_if<Object>(&value_)) {
        if (value->empty()) {
            out += "{}";
            return;
        }
        out.push_back('{');
        if (pretty) out.push_back('\n');
        for (std::size_t i = 0; i < value->size(); ++i) {
            if (pretty) append_indent(out, depth + 1);
            append_string(out, (*value)[i].first);
            out += pretty ? ": " : ":";
            (*value)[i].second.write(out, pretty, depth + 1);
            if (i + 1 != value->size()) out.push_back(',');
            if (pretty) out.push_back('\n');
        }
        if (pretty) append_indent(out, depth);
        out.push_back('}');
    }
}

}  // namespace qimen::headless::json
