// 阴盘奇门遁甲 · libqimen
// 内置内容数据（由 tools/gen-content-cpp.py 生成，勿手改）
#pragma once

#include <map>
#include <string>
#include <string_view>

namespace qimen::content {

struct GongFull {
    std::string name;
    std::string wx;
    std::string text;
};

struct TermTip {
    std::string c;
    std::string q;
    std::string jx;
    std::string g;
};

const std::map<std::string, GongFull>& gong_full();
const std::map<std::string, std::string>& shen_full();
const std::map<std::string, std::string>& xing_full();
const std::map<std::string, std::string>& men_full();
const std::map<std::string, std::string>& gan_full();
const std::map<std::string, std::string>& wu_cheng_shen();
const std::map<std::string, std::string>& wu_cheng_xing();
const std::map<std::string, std::string>& wu_cheng_men();
const std::map<std::string, std::string>& wu_cheng_gan_ke_ying();
const std::map<std::string, std::string>& wu_cheng_san_qi();
const std::map<std::string, std::string>& ge_ju81();

const std::map<std::string, TermTip>& shi_shen_tips();
const std::map<std::string, TermTip>& zhang_sheng_tips();
const std::map<std::string, TermTip>& na_yin_tips();
const std::map<std::string, TermTip>& shen_sha_tips();

/// 神煞简称 → 释义键（精确，或唯一前缀）。
std::string_view resolve_shen_sha_key(std::string_view name);
/// 神煞吉凶：吉 / 凶 / 中（查不到返回「中」）。
std::string_view shen_sha_nature(std::string_view name);

}  // namespace qimen::content
