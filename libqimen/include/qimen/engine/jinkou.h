// 阴盘奇门遁甲 · libqimen
// 金口诀：四位课体 + 起法（遁法 / 六亲课 / 隐课法 / 报数先起）
/// @file jinkou.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

// 金口诀入口。houses 固定 12 宫；可选字段表示该课法不适用，不是错误。

#include <array>
#include <expected>
#include <optional>
#include <string>
#include <vector>

#include "qimen/model/chart_result.h"
#include "qimen/engine/jinkou_shensha.h"

namespace qimen {

struct JinKouParams {
    std::optional<bool> day_time;
    int gui_ren = 1;
    std::optional<int> yue_jiang_zhi;
    int yue_jiang_mode = 1;
};

struct JinKouCourse {
    int di_fen_index = 0;
    std::string di_fen_zhi;
    std::string di_fen_gan;
    int jiang_zhi_index = 0;
    std::string ren_yuan;
    std::string ren_wu_xing;
    std::string ren_wang_shuai;
    std::string gui_shen;
    std::string gui_gan_zhi;
    std::string gui_cheng_zhi;
    std::string gui_wu_xing;
    std::string gui_wang_shuai;
    std::string jiang_shen;
    std::string jiang_gan_zhi;
    std::string jiang_wu_xing;
    std::string jiang_wang_shuai;
    std::string di_fen_wang_shuai;
    int yong_wei = 0;
};

struct JinKouPan {
    std::array<std::string, 4> si_zhu;
    std::array<std::string, 4> kong4;
    std::string yue_jiang;
    std::string yue_jiang_name;
    std::string day_night;
    std::string gui_ren_zhi;
    std::string gui_ren_dir;
    std::array<JinKouCourse, 12> houses;
    int current_index = 0;
    std::string wang_wu_xing;
    std::vector<std::string> wu_dong;
    std::vector<std::string> san_dong;
    JinKouShenShaResult shen_sha;

    const JinKouCourse& current() const;
};

/// 计算金口诀课体。
///
/// @param chart 已成功计算的奇门结果，提供四柱/节气上下文。
/// @param params 月将、贵人、昼夜等起课参数。
/// @param difen 可选地分索引；`nullopt` 自动取。
/// @return 成功返回 JinKouPan；输入或起课失败返回错误。
std::expected<JinKouPan, std::string> compute_jinkou(const ChartResult& chart,
                                                      const JinKouParams& params,
                                                      std::optional<int> difen = std::nullopt);

// ── 起法 ──────────────────────────────────────────────────────────────────
struct JinKouDunItem {
    std::string label;
    std::string note;
    std::string from_gan;
    std::string target_gan;
    int branch_index = -1;
    std::vector<int> all_branches;
    std::string zhi() const;
};

struct JinKouDunResult {
    std::string use_wei_name;
    std::string use_gan;
    std::string use_branch;
    std::string old_ren_yuan;
    std::string new_ren_yuan;
    std::vector<JinKouDunItem> items;
};

std::optional<JinKouDunResult> compute_jinkou_dun(const JinKouPan& data);

struct JinKouLiuQinItem {
    std::string name;
    std::string di_fen_zhi;
    int di_fen_index = -1;
    std::string target_wu_xing;
    std::string my_zhi;
};

std::vector<JinKouLiuQinItem> compute_jinkou_liu_qin(const ChartResult& chart,
                                                      const JinKouParams& params,
                                                      const JinKouPan& data);

struct JinKouYinKeResult {
    std::string yong_wei_name;
    std::string yong_zhi;
    int new_difen_index = -1;
    std::string new_course_text;
};

std::optional<JinKouYinKeResult> compute_jinkou_yin_ke(const ChartResult& chart,
                                                       const JinKouParams& params,
                                                       const JinKouPan& data);

struct JinKouXianQiResult {
    int number = 0;
    std::string formula;
    std::string derived_text;
    std::string derived_zhi;
    std::string derived_shen;
    int difen_index = -1;
    std::string difen_zhi;
};

std::optional<JinKouXianQiResult> compute_jinkou_xianqi_ren_yuan(
    const ChartResult& chart, const JinKouParams& params, int number);
std::optional<JinKouXianQiResult> compute_jinkou_xianqi_gui_shen(
    const ChartResult& chart, const JinKouParams& params, int number);

}  // namespace qimen
