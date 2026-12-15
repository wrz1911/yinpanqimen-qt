#include "headless.h"

#include "json.h"
#include "raw_json.h"

#include <charconv>
#include <cstddef>
#include <ctime>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "qimen/engine/bazi.h"
#include "qimen/engine/chart_engine.h"
#include "qimen/engine/chuanren.h"
#include "qimen/engine/mingli.h"
#include "qimen/engine/shanxiang.h"
#include "qimen/engine/xinpan.h"
#include "qimen/time/tyme_bridge.h"
#include "qimen/types.h"
#include "qimen/utf8.h"

namespace qimen::headless {

namespace {

using json::Json;

constexpr std::string_view kSchema = "qimen.headless.engine_raw";
constexpr int kSchemaVersion = 1;

int current_local_year() {
    const std::time_t now = std::time(nullptr);
    if (const std::tm* local = std::localtime(&now)) return local->tm_year + 1900;
    return 2026;
}

std::string ascii_lower(std::string_view text) {
    std::string out(text);
    for (char& ch : out) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return out;
}

std::optional<int> parse_int_value(std::string_view text) {
    if (text.empty()) return std::nullopt;
    int value = 0;
    const auto [ptr, ec] =
        std::from_chars(text.data(), text.data() + text.size(), value);
    if (ec != std::errc{} || ptr != text.data() + text.size()) return std::nullopt;
    return value;
}

std::optional<CivilTime> parse_civil_time(std::string_view raw) {
    while (!raw.empty() && (raw.front() == ' ' || raw.front() == '\t')) raw.remove_prefix(1);
    while (!raw.empty() && (raw.back() == ' ' || raw.back() == '\t')) raw.remove_suffix(1);
    std::string_view text = raw;
    std::size_t pos = 0;

    auto read_digits = [&](std::size_t count, int& out) -> bool {
        if (text.size() < pos + count) return false;
        int value = 0;
        for (std::size_t i = 0; i < count; ++i) {
            const char ch = text[pos + i];
            if (ch < '0' || ch > '9') return false;
            value = value * 10 + (ch - '0');
        }
        pos += count;
        out = value;
        return true;
    };
    auto expect = [&](char expected) -> bool {
        if (pos >= text.size() || text[pos] != expected) return false;
        ++pos;
        return true;
    };

    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;
    if (!read_digits(4, year) || !expect('-') || !read_digits(2, month) || !expect('-') ||
        !read_digits(2, day)) {
        return std::nullopt;
    }
    if (pos >= text.size() || (text[pos] != ' ' && text[pos] != 'T')) return std::nullopt;
    ++pos;
    if (!read_digits(2, hour) || !expect(':') || !read_digits(2, minute)) return std::nullopt;
    if (pos < text.size()) {
        if (!expect(':') || !read_digits(2, second)) return std::nullopt;
    }
    if (pos != text.size()) return std::nullopt;
    return CivilTime{year, month, day, hour, minute, second};
}

std::optional<PanType> parse_pan(std::string_view raw) {
    const std::string lower = ascii_lower(raw);
    if (lower == "shi" || raw == "时盘") return PanType::Shi;
    if (lower == "ke" || raw == "刻盘") return PanType::Ke;
    if (lower == "xin" || raw == "心盘") return PanType::Xin;
    if (lower == "shanxiang" || lower == "shan-xiang" || raw == "山向" ||
        raw == "山向奇门") {
        return PanType::ShanXiang;
    }
    if (lower == "chuanren" || lower == "chuan-ren" || raw == "穿壬") {
        return PanType::ChuanRen;
    }
    if (lower == "mingli" || lower == "ming-li" || raw == "命理" || raw == "命理奇门") {
        return PanType::MingLi;
    }
    if (const auto number = parse_int_value(raw); number && *number >= 1 && *number <= 6) {
        return pan_type_from_value(*number);
    }
    return std::nullopt;
}

std::string_view pan_key(PanType pan) {
    switch (pan) {
        case PanType::Shi: return "shi";
        case PanType::Ke: return "ke";
        case PanType::Xin: return "xin";
        case PanType::ShanXiang: return "shanxiang";
        case PanType::ChuanRen: return "chuanren";
        case PanType::MingLi: return "mingli";
    }
    return "unknown";
}

std::string_view pan_name(PanType pan) {
    return pan_type_display_name(pan);
}

std::optional<std::string> normalize_yinyang(std::string_view raw) {
    const std::string lower = ascii_lower(raw);
    if (raw == "阴" || raw == "阴遁" || lower == "yin") return "阴";
    if (raw == "阳" || raw == "阳遁" || lower == "yang") return "阳";
    return std::nullopt;
}

std::optional<std::string> normalize_gender(std::string_view raw) {
    const std::string lower = ascii_lower(raw);
    if (raw == "乾造" || raw == "男" || lower == "male" || lower == "m") return "男";
    if (raw == "坤造" || raw == "女" || lower == "female" || lower == "f") return "女";
    return std::nullopt;
}

bool valid_zi_ju(std::string_view value) {
    if (value == "自动") return true;
    if (qimen::utf8::count(value) != 2) return false;
    const std::string yin_yang = qimen::utf8::first(value);
    if (yin_yang != "阴" && yin_yang != "阳") return false;
    const std::string rest = qimen::utf8::slice(value, 1, 1);
    const auto number = parse_int_value(rest);
    return number && *number >= 1 && *number <= 9;
}

std::pair<int, std::optional<std::string>> base_ju_from_zi_ju(const std::string& value) {
    if (value == "自动") return {0, std::nullopt};
    const std::string yin_yang = qimen::utf8::first(value);
    const std::string rest = qimen::utf8::slice(value, 1, 1);
    const auto number = parse_int_value(rest);
    if (!number) return {0, std::nullopt};
    return {*number, yin_yang};
}

std::string_view help_text() {
    return R"QIMEN(qimen_headless — libqimen 原始引擎数据无头调试

用法：
  qimen_headless [选项]
  qimen_app --headless [选项]

说明：
  无头模式只调用 libqimen 公共引擎接口并逐字段输出原始请求与原始结果。
  它不创建 QApplication、不使用离屏/软件渲染、不读取或输出 UI 的
  ChartData。正常启动 GUI 时不会进入本模式，也不会产生任何调试输出。

通用选项：
  --pan <shi|ke|xin|shanxiang|chuanren|mingli|1..6>
      盘型，默认 shi（时盘）。
  --time "YYYY-MM-DD HH:MM[:SS]"
      民用时间（北京时间口径），支持空格或 T 分隔秒可选。
  --compact
      JSON 输出为单行（默认缩进显示）。
  --output <path>
      写入文件而非 stdout；错误仍写 stderr。
  --help
      显示本帮助。

时盘/刻盘/心盘：
  --custom-ju <0..9>       自选局数；0 为自动。
  --custom-yinyang <yin|yang|阴|阳>
  --xin-anchor-palace <1..9>
  --xin-deity <八神>
  --xin-heaven-stem <天盘干>
  --xin-heaven-stem2 <天盘第二干>
  --xin-earth-stem <地盘干>
  --xin-earth-stem2 <地盘第二干>
  --xin-star <九星>
  --xin-gate <八门>
      心盘提供锚点选项时追加 compute_xinpan_fill 的原始结果。

山向：
  --shanxiang-degree <角度>  向角度，默认 0。
  --shanxiang-year <年份>    山向年份；缺省时取 --time 的年份。

穿壬：
  --shi-ke <时家|刻家>
  --zi-ju <自动|阴3|阳5|...>
  --yong-shen <字符串>
  --gui-ren <自动|阳贵|阴贵>
  --nian-ming <字符串>

命理：
  --birth "YYYY-MM-DD HH:MM[:SS]"  出生时间；缺省时使用 --time。
  --gender <乾造|坤造|男|女>       默认 乾造/男。
  --name <名称>
  --now-year <年份>                默认当前公历年。

示例：
  qimen_headless --pan shi --time "2026-12-15 19:00:00"
  qimen_headless --pan chuanren --time "2026-12-15 19:00:00" --shi-ke 时家
  qimen_headless --pan shanxiang --shanxiang-degree 123 --shanxiang-year 2026
  qimen_headless --pan mingli --birth "1990-05-06 07:08:00" --gender 乾造
  qimen_app --headless --pan ke --time "2026-12-15 19:00:00" --compact

选项按盘型严格校验：不适用于当前盘型的选项会直接报错，避免静默忽略。
)QIMEN";
}

struct CliOptions {
    PanType pan = PanType::Shi;
    std::optional<CivilTime> time;
    std::optional<CivilTime> birth;
    std::string birth_source;
    int custom_ju = 0;
    std::optional<std::string> custom_yinyang;
    int shanxiang_degree = 0;
    std::optional<int> shanxiang_year;
    std::string shanxiang_year_source;
    std::string chuanren_shi_ke = "时家";
    std::string chuanren_zi_ju = "自动";
    std::optional<std::string> chuanren_yong_shen;
    std::string chuanren_gui_ren = "自动";
    std::optional<std::string> chuanren_nian_ming;
    std::string mingli_gender = "男";
    std::optional<std::string> mingli_name;
    int mingli_now_year = 0;
    bool xin_fill = false;
    std::optional<int> xin_anchor_palace;
    XinPanCell xin_cell;
    bool compact = false;
    std::optional<std::string> output;
    bool help = false;
};

bool option_allowed_for_mode(PanType pan, std::string_view name) {
    switch (pan) {
        case PanType::Shi:
        case PanType::Ke:
            return name == "--custom-ju" || name == "--custom-yinyang";
        case PanType::Xin:
            return name == "--custom-ju" || name == "--custom-yinyang" ||
                   name.starts_with("--xin-");
        case PanType::ShanXiang:
            return name == "--shanxiang-degree" || name == "--shanxiang-year";
        case PanType::ChuanRen:
            return name == "--shi-ke" || name == "--zi-ju" || name == "--yong-shen" ||
                   name == "--gui-ren" || name == "--nian-ming";
        case PanType::MingLi:
            return name == "--birth" || name == "--gender" || name == "--name" ||
                   name == "--now-year";
    }
    return false;
}

bool parse_arguments(int argc, char** argv, CliOptions& options, std::string& error) {
    std::vector<std::string> used;
    options.mingli_now_year = current_local_year();

    for (int i = 1; i < argc; ++i) {
        const std::string_view token(argv[i]);
        if (token == "--headless") continue;
        if (token == "-h") {
            options.help = true;
            continue;
        }
        if (token.size() < 3 || token.substr(0, 2) != "--") {
            error = "unexpected argument: " + std::string(token);
            return false;
        }

        std::string_view name = token;
        std::optional<std::string_view> inline_value;
        if (const auto eq = token.find('='); eq != std::string_view::npos) {
            name = token.substr(0, eq);
            inline_value = token.substr(eq + 1);
        }
        auto take_value = [&]() -> std::optional<std::string_view> {
            if (inline_value) return *inline_value;
            if (i + 1 >= argc) {
                error = "missing value for " + std::string(name);
                return std::nullopt;
            }
            ++i;
            return std::string_view(argv[i]);
        };
        auto mark_used = [&] { used.emplace_back(name); };
        auto reject_inline = [&]() -> bool {
            if (!inline_value) return true;
            error = std::string(name) + " does not take a value";
            return false;
        };

        if (name == "--help") {
            if (!reject_inline()) return false;
            options.help = true;
            continue;
        }
        if (name == "--compact") {
            if (!reject_inline()) return false;
            options.compact = true;
            mark_used();
            continue;
        }
        if (name == "--pan") {
            const auto value = take_value();
            if (!value) return false;
            const auto pan = parse_pan(*value);
            if (!pan) {
                error = "invalid --pan value: " + std::string(*value);
                return false;
            }
            options.pan = *pan;
            mark_used();
            continue;
        }
        if (name == "--time") {
            const auto value = take_value();
            if (!value) return false;
            const auto parsed = parse_civil_time(*value);
            if (!parsed) {
                error = "--time must be YYYY-MM-DD HH:MM[:SS]";
                return false;
            }
            options.time = *parsed;
            mark_used();
            continue;
        }
        if (name == "--birth") {
            const auto value = take_value();
            if (!value) return false;
            const auto parsed = parse_civil_time(*value);
            if (!parsed) {
                error = "--birth must be YYYY-MM-DD HH:MM[:SS]";
                return false;
            }
            options.birth = *parsed;
            mark_used();
            continue;
        }
        if (name == "--custom-ju") {
            const auto value = take_value();
            if (!value) return false;
            const auto number = parse_int_value(*value);
            if (!number || *number < 0 || *number > 9) {
                error = "--custom-ju must be an integer in 0..9";
                return false;
            }
            options.custom_ju = *number;
            mark_used();
            continue;
        }
        if (name == "--custom-yinyang") {
            const auto value = take_value();
            if (!value) return false;
            const auto parsed = normalize_yinyang(*value);
            if (!parsed) {
                error = "--custom-yinyang must be yin/yang or 阴/阳";
                return false;
            }
            options.custom_yinyang = *parsed;
            mark_used();
            continue;
        }
        if (name == "--shanxiang-degree") {
            const auto value = take_value();
            if (!value) return false;
            const auto number = parse_int_value(*value);
            if (!number) {
                error = "--shanxiang-degree must be an integer";
                return false;
            }
            options.shanxiang_degree = *number;
            mark_used();
            continue;
        }
        if (name == "--shanxiang-year") {
            const auto value = take_value();
            if (!value) return false;
            const auto number = parse_int_value(*value);
            if (!number || *number < 1) {
                error = "--shanxiang-year must be a positive year";
                return false;
            }
            options.shanxiang_year = *number;
            mark_used();
            continue;
        }
        if (name == "--shi-ke") {
            const auto value = take_value();
            if (!value) return false;
            if (*value != "时家" && *value != "刻家") {
                error = "--shi-ke must be 时家 or 刻家";
                return false;
            }
            options.chuanren_shi_ke = std::string(*value);
            mark_used();
            continue;
        }
        if (name == "--zi-ju") {
            const auto value = take_value();
            if (!value) return false;
            if (!valid_zi_ju(*value)) {
                error = "--zi-ju must be 自动 or 阴N/阳N (N=1..9)";
                return false;
            }
            options.chuanren_zi_ju = std::string(*value);
            mark_used();
            continue;
        }
        if (name == "--yong-shen") {
            const auto value = take_value();
            if (!value) return false;
            options.chuanren_yong_shen = std::string(*value);
            mark_used();
            continue;
        }
        if (name == "--gui-ren") {
            const auto value = take_value();
            if (!value) return false;
            if (*value != "自动" && *value != "阳贵" && *value != "阴贵") {
                error = "--gui-ren must be 自动, 阳贵 or 阴贵";
                return false;
            }
            options.chuanren_gui_ren = std::string(*value);
            mark_used();
            continue;
        }
        if (name == "--nian-ming") {
            const auto value = take_value();
            if (!value) return false;
            options.chuanren_nian_ming = std::string(*value);
            mark_used();
            continue;
        }
        if (name == "--gender") {
            const auto value = take_value();
            if (!value) return false;
            const auto parsed = normalize_gender(*value);
            if (!parsed) {
                error = "--gender must be 乾造/坤造/男/女";
                return false;
            }
            options.mingli_gender = *parsed;
            mark_used();
            continue;
        }
        if (name == "--name") {
            const auto value = take_value();
            if (!value) return false;
            options.mingli_name = std::string(*value);
            mark_used();
            continue;
        }
        if (name == "--now-year") {
            const auto value = take_value();
            if (!value) return false;
            const auto number = parse_int_value(*value);
            if (!number || *number < 1 || *number > 9999) {
                error = "--now-year must be an integer year";
                return false;
            }
            options.mingli_now_year = *number;
            mark_used();
            continue;
        }
        if (name == "--xin-anchor-palace") {
            const auto value = take_value();
            if (!value) return false;
            const auto number = parse_int_value(*value);
            if (!number || *number < 1 || *number > 9) {
                error = "--xin-anchor-palace must be an integer in 1..9";
                return false;
            }
            options.xin_anchor_palace = *number;
            options.xin_fill = true;
            mark_used();
            continue;
        }
        auto take_xin_field = [&](std::string& target) -> bool {
            const auto value = take_value();
            if (!value) return false;
            target = std::string(*value);
            options.xin_fill = true;
            mark_used();
            return true;
        };
        if (name == "--xin-deity") {
            if (!take_xin_field(options.xin_cell.deity)) return false;
            continue;
        }
        if (name == "--xin-heaven-stem") {
            if (!take_xin_field(options.xin_cell.heaven_stem)) return false;
            continue;
        }
        if (name == "--xin-heaven-stem2") {
            if (!take_xin_field(options.xin_cell.heaven_stem2)) return false;
            continue;
        }
        if (name == "--xin-earth-stem") {
            if (!take_xin_field(options.xin_cell.earth_stem)) return false;
            continue;
        }
        if (name == "--xin-earth-stem2") {
            if (!take_xin_field(options.xin_cell.earth_stem2)) return false;
            continue;
        }
        if (name == "--xin-star") {
            if (!take_xin_field(options.xin_cell.star)) return false;
            continue;
        }
        if (name == "--xin-gate") {
            if (!take_xin_field(options.xin_cell.gate)) return false;
            continue;
        }
        if (name == "--output") {
            const auto value = take_value();
            if (!value) return false;
            if (value->empty()) {
                error = "--output requires a non-empty path";
                return false;
            }
            options.output = std::string(*value);
            mark_used();
            continue;
        }

        error = "unknown option: " + std::string(name);
        return false;
    }

    if (options.help) return true;

    for (const auto& name : used) {
        if (name == "--pan" || name == "--time" || name == "--compact" ||
            name == "--output") {
            continue;
        }
        if (!option_allowed_for_mode(options.pan, name)) {
            error = "option " + name + " is not valid for pan " +
                    std::string(pan_key(options.pan));
            return false;
        }
    }

    if (options.pan == PanType::MingLi) {
        if (!options.birth && !options.time) {
            error = "mingli requires --birth or --time";
            return false;
        }
        if (!options.birth) {
            options.birth = options.time;
            options.birth_source = "time";
        } else {
            options.birth_source = "birth";
        }
    } else if (options.pan == PanType::ShanXiang) {
        if (options.shanxiang_year) {
            options.shanxiang_year_source = "option";
        } else if (options.time) {
            options.shanxiang_year = options.time->year;
            options.shanxiang_year_source = "time.year";
        } else {
            error = "shanxiang requires --shanxiang-year or --time";
            return false;
        }
    } else if (!options.time) {
        error = "missing required --time";
        return false;
    }

    if (options.pan == PanType::Xin && options.xin_fill && !options.xin_anchor_palace) {
        error = "xinpan fill requires --xin-anchor-palace (1..9)";
        return false;
    }
    return true;
}

struct ExecutionResult {
    bool ok = true;
    std::string error;
    std::string error_kind;
    Json steps = Json::array();
    Json checks = Json::array();
    int step_count = 0;
};

void add_step(ExecutionResult& result, std::string_view stage, std::string_view function,
              Json request, Json output) {
    ++result.step_count;
    result.steps.push(json::object({
        {"step", result.step_count},
        {"stage", std::string(stage)},
        {"function", std::string(function)},
        {"request", std::move(request)},
        {"result", std::move(output)},
    }));
}

void add_error_step(ExecutionResult& result, std::string_view stage, std::string_view function,
                    Json request, std::string_view message) {
    ++result.step_count;
    result.steps.push(json::object({
        {"step", result.step_count},
        {"stage", std::string(stage)},
        {"function", std::string(function)},
        {"request", std::move(request)},
        {"error", std::string(message)},
    }));
}

void record_engine_failure(ExecutionResult& result, std::string_view stage,
                           std::string_view function, Json request,
                           std::string_view message) {
    add_error_step(result, stage, function, std::move(request), message);
    result.ok = false;
    result.error_kind = "engine";
    result.error = std::string(message);
}

void add_check(ExecutionResult& result, std::string_view name, bool ok, std::string detail) {
    result.checks.push(json::object({
        {"name", std::string(name)},
        {"ok", ok},
        {"detail", std::move(detail)},
    }));
    if (!ok && result.ok) {
        result.ok = false;
        result.error_kind = "check";
        result.error = "check failed: " + std::string(name);
    }
}

void check_solar_context(ExecutionResult& result, const time::SolarContext& context) {
    const bool ok = !context.year_gz.empty() && !context.month_gz.empty() &&
                    !context.day_gz.empty() && !context.hour_gz.empty();
    add_check(result, "solar_context_pillars", ok,
              "resolve_time must return non-empty year/month/day/hour gan-zhi");
}

void check_chuanren_context(ExecutionResult& result, const time::ChuanRenContext& context) {
    const bool ok = !context.year_gz.empty() && !context.month_gz.empty() &&
                    !context.day_gz.empty() && !context.hour_gz.empty() &&
                    !context.day_stem.empty() && !context.day_branch.empty();
    add_check(result, "chuanren_context_pillars", ok,
              "resolve_chuanren_time must return non-empty pillars and day stem/branch");
}

void check_chart_result(ExecutionResult& result, const ChartResult& chart) {
    bool shape = true;
    for (int g = 1; g <= 9; ++g) {
        const bool present = chart.palaces[static_cast<std::size_t>(g)].has_value();
        if (g == 5) {
            shape = shape && !present;
        } else {
            shape = shape && present;
        }
    }
    add_check(result, "chart_result_palace_shape", shape,
              "palaces[1..4,6..9] present and palaces[5] empty");

    const bool ju_ok = chart.ju_num >= 1 && chart.ju_num <= 9 &&
                       (chart.yin_yang == "阴" || chart.yin_yang == "阳");
    add_check(result, "chart_result_ju_and_yinyang", ju_ok,
              "ju_num in 1..9 and yin_yang is 阴/阳");

    const bool zf_ok = chart.zf.palace >= 1 && chart.zf.palace <= 9;
    const bool zs_ok = chart.zs.palace >= 1 && chart.zs.palace <= 9;
    const bool ma_ok = chart.ma.palace >= 1 && chart.ma.palace <= 9;
    add_check(result, "chart_result_located", zf_ok && zs_ok && ma_ok,
              "zhi_fu, zhi_shi and ma palace numbers must be in 1..9");

    const bool pillars_ok = !chart.si_zhu.year.gan_zhi.empty() &&
                            !chart.si_zhu.month.gan_zhi.empty() &&
                            !chart.si_zhu.day.gan_zhi.empty() &&
                            !chart.si_zhu.hour.gan_zhi.empty();
    add_check(result, "chart_result_four_pillars", pillars_ok,
              "ChartResult.si_zhu must contain four non-empty pillars");
}

void check_chuanren_result(ExecutionResult& result, const ChuanRenResult& chart) {
    bool ring_ok = true;
    for (std::size_t i = 1; i <= 12; ++i) {
        ring_ok = ring_ok && chart.tian_pan[i].has_value() && !chart.tian_pan[i]->empty();
        ring_ok = ring_ok && chart.tian_gans[i].has_value() && !chart.tian_gans[i]->empty();
        ring_ok = ring_ok && chart.tian_jiangs[i].has_value() && !chart.tian_jiangs[i]->empty();
    }
    bool duty_ok = true;
    for (const auto& value : chart.duty_by_branch) duty_ok = duty_ok && !value.empty();
    add_check(result, "chuanren_twelve_ring", ring_ok && duty_ok,
              "tian_pan/tian_gans/tian_jiangs[1..12] and duty_by_branch[0..11] non-empty");
}

void check_mingli_result(ExecutionResult& result, const MingLiResult& chart) {
    const bool pillars_ok = !chart.si_zhu[0].empty() && !chart.si_zhu[1].empty() &&
                            !chart.si_zhu[2].empty() && !chart.si_zhu[3].empty();
    add_check(result, "mingli_four_pillars", pillars_ok,
              "MingLiResult.si_zhu must contain four non-empty pillars");
    add_check(result, "mingli_components",
              chart.qr.has_value() && chart.bz.has_value() && chart.bz_full.has_value(),
              "MingLiResult must contain qr, bz and bz_full");
    if (chart.qr) check_chart_result(result, *chart.qr);
}

ChartRequest make_chart_request(const CivilTime& time, PanType pan, int custom_ju,
                                std::optional<std::string> custom_yinyang) {
    ChartRequest request;
    request.year = time.year;
    request.month = time.month;
    request.day = time.day;
    request.hour = time.hour;
    request.minute = time.minute;
    request.pan_type = pan;
    request.custom_ju = custom_ju;
    request.custom_ju_yinyang = std::move(custom_yinyang);
    return request;
}

Json inputs_json(const CliOptions& options) {
    Json inputs = Json::object();
    inputs.set("pan", pan_key(options.pan));
    inputs.set("pan_name", pan_name(options.pan));
    inputs.set("pan_type_id", pan_type_value(options.pan));
    inputs.set("time", options.time ? raw::to_json(*options.time) : Json());

    if (options.pan == PanType::Shi || options.pan == PanType::Ke ||
        options.pan == PanType::Xin) {
        inputs.set("custom_ju", options.custom_ju);
        inputs.set("custom_ju_yinyang",
                   options.custom_yinyang ? Json(*options.custom_yinyang) : Json());
    }
    if (options.pan == PanType::Xin) {
        if (options.xin_fill) {
            inputs.set("xinpan_fill",
                       json::object({
                           {"anchor_palace", *options.xin_anchor_palace},
                           {"anchor", raw::to_json(options.xin_cell)},
                       }));
        } else {
            inputs.set("xinpan_fill", Json());
        }
    }
    if (options.pan == PanType::ShanXiang) {
        inputs.set("shanxiang_degree", options.shanxiang_degree);
        inputs.set("shanxiang_year", *options.shanxiang_year);
        inputs.set("shanxiang_year_source", options.shanxiang_year_source);
    }
    if (options.pan == PanType::ChuanRen) {
        inputs.set("shi_ke", options.chuanren_shi_ke);
        inputs.set("zi_ju", options.chuanren_zi_ju);
        inputs.set("yong_shen",
                   options.chuanren_yong_shen ? Json(*options.chuanren_yong_shen) : Json());
        inputs.set("gui_ren", options.chuanren_gui_ren);
        inputs.set("nian_ming",
                   options.chuanren_nian_ming ? Json(*options.chuanren_nian_ming) : Json());
    }
    if (options.pan == PanType::MingLi) {
        inputs.set("birth", options.birth ? raw::to_json(*options.birth) : Json());
        inputs.set("birth_source", options.birth_source);
        inputs.set("gender", options.mingli_gender);
        inputs.set("name", options.mingli_name ? Json(*options.mingli_name) : Json());
        inputs.set("now_year", options.mingli_now_year);
    }
    return inputs;
}

Json index_conventions() {
    return json::object({
        {"engine_arrays",
         "数组保留 libqimen 原始下标，不重排、不转成 0/1 起始；下标 0 是否为占位"
         "取决于结构体，见下面各条。"},
        {"chart_result",
         "palaces/hidden_stems 长度为 10，1..9 对应九宫，0 不使用；"
         "palaces[5] 可为 null；tian_men/di_hu 为 12 项，0..11 为地支索引；"
         "si_zhu.minute 仅部分盘型有值。"},
        {"chuanren",
         "tian_pan/tian_gans/tian_jiangs 长度为 13，1..12 有效；"
         "tgsz/dzsz 长度为 5，1..4 有效；duty_by_branch 长度为 12，"
         "按地支 0..11。"},
        {"shanxiang",
         "compute_shanxiang 一次返回 13 张副盘；palaces/expectations 长度为 10，"
         "1..9 对应宫号；kong_palaces 同。"},
        {"xinpan",
         "cells/an_gan 长度为 9，按宫号 1..9 顺序存放；未计算的宫为空字符串。"},
    });
}

ExecutionResult execute(const CliOptions& options) {
    ExecutionResult result;
    auto reject_engine_error = [&](std::string_view stage, std::string_view function,
                                   Json request, std::string_view message) {
        record_engine_failure(result, stage, function, std::move(request), message);
    };

    if (options.pan == PanType::Shi || options.pan == PanType::Ke ||
        options.pan == PanType::Xin) {
        const CivilTime& time = *options.time;
        ChartRequest request = make_chart_request(time, options.pan, options.custom_ju,
                                                  options.custom_yinyang);
        const Json request_json = raw::to_json(request);
        const auto solar = time::resolve_time(request);
        if (!solar) {
            reject_engine_error("resolve_time", "qimen::time::resolve_time", request_json,
                                solar.error());
            return result;
        }
        add_step(result, "resolve_time", "qimen::time::resolve_time", request_json,
                 raw::to_json(*solar));
        check_solar_context(result, *solar);

        const auto chart = compute_chart(request);
        if (!chart) {
            reject_engine_error("compute_chart", "qimen::compute_chart", request_json,
                                chart.error());
            return result;
        }
        add_step(result, "compute_chart", "qimen::compute_chart", request_json,
                 raw::to_json(*chart));
        check_chart_result(result, *chart);

        if (options.pan == PanType::Xin && options.xin_fill) {
            XinPanFillInput input;
            input.anchor_palace = *options.xin_anchor_palace;
            input.is_yin = chart->is_y;
            input.si_zhu = {
                chart->si_zhu.year.gan_zhi,
                chart->si_zhu.month.gan_zhi,
                chart->si_zhu.day.gan_zhi,
                chart->si_zhu.hour.gan_zhi,
            };
            input.anchor = options.xin_cell;
            const XinPanFillResult fill = compute_xinpan_fill(input);
            add_step(result, "compute_xinpan_fill", "qimen::compute_xinpan_fill",
                     raw::to_json(input), raw::to_json(fill));
            if (!fill.error.empty()) {
                if (result.ok) {
                    result.ok = false;
                    result.error_kind = "engine";
                    result.error = fill.error;
                }
                add_check(result, "xinpan_fill_success", false, fill.error);
            } else {
                add_check(result, "xinpan_fill_success", true,
                          "compute_xinpan_fill returned no error");
                const bool ju_ok = fill.ju_gong >= 1 && fill.ju_gong <= 9;
                add_check(result, "xinpan_fill_ju_gong", ju_ok,
                          "root palace must be in 1..9");
            }
        }
        return result;
    }

    if (options.pan == PanType::ShanXiang) {
        const int degree = options.shanxiang_degree;
        const int year = *options.shanxiang_year;
        const Json request = json::object({
            {"degree", degree},
            {"year", year},
        });
        const auto items = compute_shanxiang(degree, year);
        Json output = Json::array();
        for (const auto& item : items) output.push(raw::to_json(item));
        add_step(result, "compute_shanxiang", "qimen::compute_shanxiang", request,
                 std::move(output));
        add_check(result, "shanxiang_variant_count", items.size() == 13,
                  "compute_shanxiang must return 13 variants");
        return result;
    }

    if (options.pan == PanType::ChuanRen) {
        const CivilTime& time = *options.time;
        const ChartRequest time_request = make_chart_request(time, PanType::Shi, 0, std::nullopt);
        const Json time_request_json = raw::to_json(time_request);
        const auto context = time::resolve_chuanren_time(time_request);
        if (!context) {
            reject_engine_error("resolve_chuanren_time", "qimen::time::resolve_chuanren_time",
                                time_request_json, context.error());
            return result;
        }
        add_step(result, "resolve_chuanren_time", "qimen::time::resolve_chuanren_time",
                 time_request_json, raw::to_json(*context));
        check_chuanren_context(result, *context);

        ChuanRenRequest chuanren;
        chuanren.year = time.year;
        chuanren.month = time.month;
        chuanren.day = time.day;
        chuanren.hour = time.hour;
        chuanren.minute = time.minute;
        chuanren.shi_ke = options.chuanren_shi_ke;
        chuanren.zi_ju = options.chuanren_zi_ju;
        chuanren.yong_shen = options.chuanren_yong_shen;
        chuanren.gui_ren = options.chuanren_gui_ren;
        chuanren.nian_ming = options.chuanren_nian_ming;
        const Json chuanren_request_json = raw::to_json(chuanren);
        const auto chuanren_result = compute_chuanren(chuanren);
        if (!chuanren_result) {
            reject_engine_error("compute_chuanren", "qimen::compute_chuanren",
                                chuanren_request_json, chuanren_result.error());
            return result;
        }
        add_step(result, "compute_chuanren", "qimen::compute_chuanren",
                 chuanren_request_json, raw::to_json(*chuanren_result));
        check_chuanren_result(result, *chuanren_result);

        const auto [custom_ju, custom_yinyang] = base_ju_from_zi_ju(options.chuanren_zi_ju);
        const ChartRequest base_request =
            make_chart_request(time,
                               options.chuanren_shi_ke == "刻家" ? PanType::Ke : PanType::Shi,
                               custom_ju, custom_yinyang);
        const Json base_request_json = raw::to_json(base_request);
        const auto base_result = compute_chart(base_request);
        if (!base_result) {
            reject_engine_error("compute_chart", "qimen::compute_chart", base_request_json,
                                base_result.error());
            return result;
        }
        add_step(result, "compute_chart", "qimen::compute_chart", base_request_json,
                 raw::to_json(*base_result));
        check_chart_result(result, *base_result);
        return result;
    }

    if (options.pan == PanType::MingLi) {
        const CivilTime& birth = *options.birth;
        const ChartRequest time_request =
            make_chart_request(birth, PanType::Shi, 0, std::nullopt);
        const Json time_request_json = raw::to_json(time_request);
        const auto solar = time::resolve_time(time_request);
        if (!solar) {
            reject_engine_error("resolve_time", "qimen::time::resolve_time", time_request_json,
                                solar.error());
            return result;
        }
        add_step(result, "resolve_time", "qimen::time::resolve_time", time_request_json,
                 raw::to_json(*solar));
        check_solar_context(result, *solar);

        // 命理聚合层内部会依次调用 compute_chart / compute_bazi / 大运。
        // 这里把可独立复现的原始子调用单独记录下来；聚合结果仍由
        // compute_mingli 原样给出。
        const ChartRequest base_request =
            make_chart_request(birth, PanType::Shi, 0, std::nullopt);
        const Json base_request_json = raw::to_json(base_request);
        const auto base_result = compute_chart(base_request);
        if (!base_result) {
            reject_engine_error("compute_chart", "qimen::compute_chart", base_request_json,
                                base_result.error());
            return result;
        }
        add_step(result, "compute_chart", "qimen::compute_chart", base_request_json,
                 raw::to_json(*base_result));
        check_chart_result(result, *base_result);

        BaZiRequest bazi_request;
        bazi_request.year = birth.year;
        bazi_request.month = birth.month;
        bazi_request.day = birth.day;
        bazi_request.hour = birth.hour;
        bazi_request.minute = birth.minute;
        bazi_request.gender = options.mingli_gender;
        bazi_request.name = options.mingli_name.value_or("未知");
        bazi_request.now_year = options.mingli_now_year;
        const Json bazi_request_json = raw::to_json(bazi_request);
        const auto bazi = compute_bazi(bazi_request);
        if (!bazi) {
            reject_engine_error("compute_bazi", "qimen::compute_bazi", bazi_request_json,
                                bazi.error());
            return result;
        }
        add_step(result, "compute_bazi", "qimen::compute_bazi", bazi_request_json,
                 raw::to_json(*bazi));

        MingLiRequest request;
        request.year = birth.year;
        request.month = birth.month;
        request.day = birth.day;
        request.hour = birth.hour;
        request.minute = birth.minute;
        request.gender = options.mingli_gender;
        request.name = options.mingli_name.value_or("未知");
        request.now_year = options.mingli_now_year;
        const Json request_json = raw::to_json(request);
        const auto chart = compute_mingli(request);
        if (!chart) {
            reject_engine_error("compute_mingli", "qimen::compute_mingli", request_json,
                                chart.error());
            return result;
        }
        add_step(result, "compute_mingli", "qimen::compute_mingli", request_json,
                 raw::to_json(*chart));
        check_mingli_result(result, *chart);
        return result;
    }

    result.ok = false;
    result.error_kind = "usage";
    result.error = "unknown pan";
    return result;
}

Json build_root(const CliOptions& options, const ExecutionResult& result) {
    Json provenance = json::object({
        {"engine", "libqimen"},
        {"interface", "public_engine_api"},
        {"ui_contract", false},
        {"data_profile", "engine_raw"},
    });
    Json error = result.ok ? Json()
                           : json::object({
                                 {"kind", result.error_kind},
                                 {"message", result.error},
                             });
    return json::object({
        {"schema", std::string(kSchema)},
        {"schema_version", kSchemaVersion},
        {"ok", result.ok},
        {"mode", pan_key(options.pan)},
        {"mode_name", pan_name(options.pan)},
        {"inputs", inputs_json(options)},
        {"steps", result.steps},
        {"checks", result.checks},
        {"error", std::move(error)},
        {"provenance", std::move(provenance)},
        {"index_conventions", index_conventions()},
    });
}

}  // namespace

bool is_invocation(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (argv[i] != nullptr && std::string_view(argv[i]) == "--headless") return true;
    }
    return false;
}

int run(int argc, char** argv, std::ostream& out, std::ostream& err) {
    CliOptions options;
    std::string error;
    if (!parse_arguments(argc, argv, options, error)) {
        err << "qimen_headless: " << error << '\n';
        err << "run with --help for usage\n";
        return 2;
    }
    if (options.help) {
        out << help_text();
        return 0;
    }

    std::ofstream file;
    std::ostream* target = &out;
    if (options.output) {
        file.open(*options.output, std::ios::binary | std::ios::trunc);
        if (!file) {
            err << "qimen_headless: cannot open output file: " << *options.output << '\n';
            return 1;
        }
        target = &file;
    }

    const ExecutionResult result = execute(options);
    const Json root = build_root(options, result);
    const std::string text = root.dump(!options.compact);
    target->write(text.data(), static_cast<std::streamsize>(text.size()));
    target->put('\n');
    target->flush();
    if (!*target) {
        err << "qimen_headless: failed to write output\n";
        return 1;
    }
    if (!result.ok) {
        err << "qimen_headless: " << result.error << '\n';
        return 1;
    }
    return 0;
}

int run(int argc, char** argv) {
    return run(argc, argv, std::cout, std::cerr);
}

}  // namespace qimen::headless
