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
    std::optional<bool> day_time;  ///< 昼夜
    int gui_ren = 1;  ///< 贵人
    std::optional<int> yue_jiang_zhi;  ///< 月将地支
    int yue_jiang_mode = 1;  ///< 月将取法（1=交节，0=中气）
};

struct JinKouCourse {
    int di_fen_index = 0;  ///< 地分索引
    std::string di_fen_zhi;  ///< 地分地支
    std::string di_fen_gan;  ///< 地分天干
    int jiang_zhi_index = 0;  ///< 将神地支索引
    std::string ren_yuan;  ///< 人元
    std::string ren_wu_xing;  ///< 人元五行
    std::string ren_wang_shuai;  ///< 人元旺衰（按当前课四位五行统一判定）
    std::string gui_shen;  ///< 贵神
    std::string gui_gan_zhi;  ///< 贵神干支
    std::string gui_cheng_zhi;  ///< 贵神乘支
    std::string gui_wu_xing;  ///< 贵神五行
    std::string gui_wang_shuai;  ///< 贵神旺衰（按当前课四位五行统一判定）
    std::string jiang_shen;  ///< 将神
    std::string jiang_gan_zhi;  ///< 将神干支
    std::string jiang_wu_xing;  ///< 将神五行
    std::string jiang_wang_shuai;  ///< 将神旺衰（按当前课四位五行统一判定）
    std::string di_fen_wang_shuai;  ///< 地分旺衰（按当前课四位五行统一判定）
    int yong_wei = 0;  ///< 用位
};

struct JinKouPan {
    std::array<std::string, 4> si_zhu;  ///< 四柱
    std::array<std::string, 4> kong4;  ///< 四空
    std::string yue_jiang;  ///< 月将
    std::string yue_jiang_name;  ///< 月将名
    std::string day_night;  ///< 昼夜
    std::string gui_ren_zhi;  ///< 贵人地支
    std::string gui_ren_dir;  ///< 贵人方向
    std::array<JinKouCourse, 12> houses;  ///< 十二课
    int current_index = 0;  ///< 当前课索引
    std::string wang_wu_xing;  ///< 旺五行（按当前课四位）
    std::vector<std::string> wu_dong;  ///< 五动
    std::vector<std::string> san_dong;  ///< 三动
    JinKouShenShaResult shen_sha;  ///< 神煞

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
    std::string label;  ///< 标签
    std::string note;  ///< 说明
    std::string from_gan;  ///< 起始天干
    std::string target_gan;  ///< 目标天干
    int branch_index = -1;  ///< 地支索引
    std::vector<int> all_branches;  ///< 全部地支
    std::string zhi() const;
};

struct JinKouDunResult {
    std::string use_wei_name;  ///< 用位名
    std::string use_gan;  ///< 用干
    std::string use_branch;  ///< 用支
    std::string old_ren_yuan;  ///< 旧人元
    std::string new_ren_yuan;  ///< 新人元
    std::vector<JinKouDunItem> items;  ///< 条目
};

/// 按课体十二位推演金口诀遁法；无可用结果返回 nullopt。
std::optional<JinKouDunResult> compute_jinkou_dun(const JinKouPan& data);

struct JinKouLiuQinItem {
    std::string name;  ///< 名称
    std::string di_fen_zhi;  ///< 地分地支
    int di_fen_index = -1;  ///< 地分索引
    std::string target_wu_xing;  ///< 目标五行
    std::string my_zhi;  ///< 本地支
};

/// 金口诀六亲推断；按课体顺序返回每个位置的结果。
std::vector<JinKouLiuQinItem> compute_jinkou_liu_qin(const ChartResult& chart,
                                                      const JinKouParams& params,
                                                      const JinKouPan& data);

struct JinKouYinKeResult {
    std::string yong_wei_name;  ///< 用位名
    std::string yong_zhi;  ///< 用支
    int new_difen_index = -1;  ///< 新地分索引
    std::string new_course_text;  ///< 新课体文本
};

/// 金口诀阴课/阳课推演；不适用时返回 nullopt。
std::optional<JinKouYinKeResult> compute_jinkou_yin_ke(const ChartResult& chart,
                                                       const JinKouParams& params,
                                                       const JinKouPan& data);

struct JinKouXianQiResult {
    int number = 0;  ///< 局数
    std::string formula;  ///< 公式
    std::string derived_text;  ///< 推演文本
    std::string derived_zhi;  ///< 推演地支
    std::string derived_shen;  ///< 推演神
    int difen_index = -1;  ///< 地分索引
    std::string difen_zhi;  ///< 地分
};

/// 金口诀仙气：人元起法；number 为要推演的位序。
std::optional<JinKouXianQiResult> compute_jinkou_xianqi_ren_yuan(
    const ChartResult& chart, const JinKouParams& params, int number);
/// 金口诀仙气：贵神起法；number 为要推演的位序。
std::optional<JinKouXianQiResult> compute_jinkou_xianqi_gui_shen(
    const ChartResult& chart, const JinKouParams& params, int number);

}  // namespace qimen
