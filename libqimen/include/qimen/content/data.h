// 阴盘奇门遁甲 · libqimen
// 内置内容数据（由 tools/gen-content-cpp.py 生成，勿手改）。
//
// 契约：
// - 所有返回的 map 都是只读的生成表，键是中文显示名（如“天蓬”“子”）；
// - 调用方只能 find/遍历，不得修改；
// - shen_sha_tips 的“唯一前缀”解析依赖稳定遍历顺序，不要改成无序容器；
// - 这些表是术语/释义内容，不是算法结果 ABI。
#pragma once

#include <functional>
#include <map>
#include <string>
#include <string_view>

namespace qimen::content {

/// 只读内容表：键为显示名，使用透明比较器，查找时可直接传 string_view。
template <typename T>
using ContentMap = std::map<std::string, T, std::less<>>;

/// 九宫术语。键为宫号字符串（"1"…"9"）。
struct GongFull {
    std::string name;  ///< 名称
    std::string wx;  ///< 五行
    std::string text;  ///< 文本
};

/// 术语释义。字段分别对应：概念、来源/规则、吉凶、古籍原文。
struct TermTip {
    std::string c;  ///< 概念
    std::string q;  ///< 来源/规则
    std::string jx;  ///< 吉凶
    std::string g;  ///< 古籍原文
};

/// 九宫术语表；只读。
const ContentMap<GongFull>& gong_full();
/// 八神术语表；只读。
const ContentMap<std::string>& shen_full();
/// 九星术语表；只读。
const ContentMap<std::string>& xing_full();
/// 八门术语表；只读。
const ContentMap<std::string>& men_full();
/// 天干术语表；只读。
const ContentMap<std::string>& gan_full();
/// 五行成象：八神部分；只读。
const ContentMap<std::string>& wu_cheng_shen();
/// 五行成象：九星部分；只读。
const ContentMap<std::string>& wu_cheng_xing();
/// 五行成象：八门部分；只读。
const ContentMap<std::string>& wu_cheng_men();
/// 五行成象：天干克应部分；只读。
const ContentMap<std::string>& wu_cheng_gan_ke_ying();
/// 五行成象：三奇部分；只读。
const ContentMap<std::string>& wu_cheng_san_qi();
/// 八十一格局释义；只读。
const ContentMap<std::string>& ge_ju81();
/// 十神释义；只读。
const ContentMap<TermTip>& shi_shen_tips();
/// 十二长生释义；只读。
const ContentMap<TermTip>& zhang_sheng_tips();
/// 纳音释义；只读。
const ContentMap<TermTip>& na_yin_tips();
/// 神煞释义；只读，唯一前缀解析依赖稳定顺序。
const ContentMap<TermTip>& shen_sha_tips();

/// 神煞简称 → 释义键（精确，或唯一前缀）。
std::string_view resolve_shen_sha_key(std::string_view name);
/// 神煞吉凶：吉 / 凶 / 中（查不到返回「中」）。
std::string_view shen_sha_nature(std::string_view name);

}  // namespace qimen::content
