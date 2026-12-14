#include "qimen/engine/shensha.h"

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <vector>

#include "qimen/constants/shensha_rules.h"
#include "qimen/utf8.h"

namespace qimen {

namespace {

std::string at(const std::vector<std::string>& v, std::size_t i) {
    return i < v.size() ? v[i] : std::string();
}

std::string value_of(int code, const std::vector<std::string>& g,
                     const std::vector<std::string>& z, const std::vector<std::string>& gz,
                     const std::vector<std::string>& ny) {
    if (code >= 1 && code <= 4) return at(g, static_cast<std::size_t>(code - 1));
    if (code == 5) return at(g, 4);
    if (code == 6) return at(g, 5);
    if (code >= 7 && code <= 10) return at(z, static_cast<std::size_t>(code - 7));
    if (code == 11) return at(z, 4);
    if (code == 12) return at(z, 5);
    if (code >= 13 && code <= 16) return at(gz, static_cast<std::size_t>(code - 13));
    if (code == 19) return at(gz, 4);
    if (code >= 23 && code <= 26) return at(gz, static_cast<std::size_t>(code - 23));
    if (code == 17 || code == 20 || code == 21 || code == 22) {
        const std::size_t k = code == 17 ? 0 : code == 20 ? 1 : code == 21 ? 2 : 3;
        const std::string s = at(ny, k);
        return s.empty() ? std::string() : utf8::at_str(s, utf8::count(s) - 1);
    }
    if (code == 18) {
        std::string out;
        for (std::size_t i = 0; i < 4 && i < g.size(); ++i) out += g[i];
        return out;
    }
    return {};
}

int pillar_of(int code) {
    if (code >= 1 && code <= 4) return code - 1;
    if (code >= 7 && code <= 10) return code - 7;
    if (code >= 13 && code <= 16) return code - 13;
    if (code >= 23 && code <= 26) return code - 23;
    if (code == 17) return 0;
    if (code == 20) return 1;
    if (code == 21) return 2;
    if (code == 22) return 3;
    if (code == 5 || code == 11 || code == 19) return 4;
    if (code == 6 || code == 12) return 5;
    return -1;
}

void suppress(std::vector<std::string>& names, std::string_view higher, std::string_view lower) {
    const auto hi = std::ranges::find(names, higher);
    if (hi == names.end()) return;
    const auto lo = std::ranges::find(names, lower);
    if (lo != names.end()) names.erase(lo);
}

}  // namespace

std::array<std::vector<std::string>, 6> compute_shensha(
    const std::vector<BaziPillar>& pillars, const std::string& gender,
    const std::optional<std::string>& yun_gz, const std::optional<std::string>& ln_gz) {
    const bool has_extra = (yun_gz && !yun_gz->empty()) || (ln_gz && !ln_gz->empty());

    std::vector<std::string> g, z, gz, ny;
    for (const auto& p : pillars) {
        g.push_back(p.gan);
        z.push_back(p.zhi);
        gz.push_back(p.gz);
        ny.push_back(p.na_yin);
    }
    if (has_extra) {
        const std::string yg = yun_gz.value_or("");
        const std::string lg = ln_gz.value_or("");
        g.push_back(yg.empty() ? std::string() : utf8::first(yg));
        g.push_back(lg.empty() ? std::string() : utf8::first(lg));
        z.push_back(utf8::count(yg) > 1 ? utf8::at_str(yg, 1) : std::string());
        z.push_back(utf8::count(lg) > 1 ? utf8::at_str(lg, 1) : std::string());
        gz.push_back(yg);
    }

    const int top = has_extra ? 5 : 3;
    std::array<std::vector<std::string>, 6> output;
    std::array<std::vector<std::string>, 6> seen;
    for (auto& v : output) v.reserve(16);
    for (auto& v : seen) v.reserve(16);

    auto mark = [&](int pillar_index, const std::string& name) {
        if (pillar_index < 0 || pillar_index > top) return;
        auto& names = seen[static_cast<std::size_t>(pillar_index)];
        if (std::ranges::find(names, name) != names.end()) return;
        names.push_back(name);
        output[static_cast<std::size_t>(pillar_index)].push_back(name);
    };

    const bool year_yang = !g.empty() && !g[0].empty() &&
                           std::string_view("甲丙戊庚壬").find(utf8::first(g[0])) !=
                               std::string_view::npos;
    const int table_no = (year_yang == (gender == "男")) ? 1 : 2;

    for (const auto& rule : shensha::rules()) {
        if (rule.x != 0 && rule.x != table_no) continue;

        for (int mc : rule.m) {
            const std::string key = value_of(mc, g, z, gz, ny);
            if (key.empty()) continue;

            std::string hit;
            if (rule.d.find(key) != rule.d.end()) {
                hit = key;
            } else if (mc == 18) {
                for (const auto& [k, v] : rule.d) {
                    if (key.find(k) != std::string::npos) {
                        hit = k;
                        break;
                    }
                }
            }
            if (hit.empty()) continue;

            if (rule.t.empty()) {
                if (mc == 18) {
                    const std::size_t pos = key.find(hit);
                    const std::size_t cp = utf8::count(std::string_view(key).substr(0, pos));
                    mark(static_cast<int>(cp + utf8::count(hit) - 1), std::string(rule.name));
                } else {
                    mark(pillar_of(mc), std::string(rule.name));
                }
                continue;
            }

            const auto dit = rule.d.find(hit);
            if (dit == rule.d.end() || dit->second.empty()) continue;
            const std::string& target = dit->second;

            for (int tc : rule.t) {
                if (tc == mc) continue;
                const std::string val = value_of(tc, g, z, gz, ny);
                if (!val.empty() && target.find(val) != std::string::npos) {
                    mark(pillar_of(tc), std::string(rule.name));
                }
            }
        }
    }

    for (auto& names : output) {
        suppress(names, "正学堂", "学堂");
        suppress(names, "正词馆", "词馆");
    }

    std::array<std::vector<std::string>, 6> ordered;
    for (std::size_t i = 0; i < output.size(); ++i) {
        for (auto name : shensha::order()) {
            if (std::ranges::contains(output[i], name)) {
                ordered[i].emplace_back(name);
            }
        }
    }
    return ordered;
}

}  // namespace qimen
