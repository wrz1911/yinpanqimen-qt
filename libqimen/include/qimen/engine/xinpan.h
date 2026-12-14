// 阴盘奇门遁甲 · libqimen
// 心盘「以此宫推算全盘」
/// @file xinpan.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

// 心盘推演入口。输入不足时返回带 error 的结果，不抛异常。

#include <array>
#include <utility>
#include <string>
#include <vector>

#include "qimen/model/chart_data.h"

namespace qimen {

struct XinPanCell {
    std::string deity;  ///< 八神
    std::string heaven_stem;  ///< 天盘干
    std::string heaven_stem2;  ///< 天盘第二干
    std::string earth_stem;  ///< 地盘干
    std::string earth_stem2;  ///< 地盘第二干
    std::string star;  ///< 九星
    std::string gate;  ///< 八门

    std::string heaven_text() const { return heaven_stem + heaven_stem2; }
    std::string earth_text() const { return earth_stem + earth_stem2; }
    bool can_anchor() const {
        return !earth_stem.empty() && !heaven_stem.empty() && !deity.empty();
    }
};

struct XinPanFillInput {
    int anchor_palace = 5;  ///< 锚点宫
    bool is_yin = true;  ///< 是否阴遁
    std::vector<std::string> si_zhu;  ///< 四柱
    XinPanCell anchor;  ///< 锚点宫内容
};

struct XinPanFillResult {
    int ju_gong = 0;  ///< 局宫
    std::array<XinPanCell, 9> cells;  ///< 九宫单元
    std::array<std::string, 9> an_gan;  ///< 暗干
    std::string error;  ///< 错误文本
};

/// 按锚点宫推演心盘。
///
/// @param input 锚点宫、阴/阳、四柱和锚点内容。
/// @return 结果对象；输入不足时 `error` 非空，不抛业务异常。
XinPanFillResult compute_xinpan_fill(const XinPanFillInput& input);

/// 坤 2 地盘「戊」的两种取局结果：{2局, 5局}。
std::pair<std::string, std::string> xinpan_kun2_options(bool is_yin);

/// 飞步序列（从局宫起，阴逆阳顺）。
std::array<int, 9> xinpan_build_fly_order(int ju_gong, bool is_yin);

/// 把「以此宫推算全盘」结果叠加到已生成的 ChartData。
///
/// 负责写入九宫符号、暗干与天/地盘四害状态；fill.error 非空时不修改 chart。
/// @return 是否成功应用。
bool apply_xinpan_fill(ChartData& chart, const XinPanFillResult& fill);

/// 把单宫手动编辑叠加到已生成的 ChartData（含四害重算）。
///
/// 宫号 1–9；中宫 5 不接受编辑。无效宫号不修改 chart。
/// @return 是否成功应用。
bool apply_xinpan_cell(ChartData& chart, int palace_number, const XinPanCell& cell);

}  // namespace qimen
