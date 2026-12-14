// 阴盘奇门遁甲 · libqimen
// 术数名称与查表（QimenNames）
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "qimen/types.h"

namespace qimen::names {

// ── 天干 / 地支 / 六十甲子 ────────────────────────────────────────────────
inline constexpr std::array<std::string_view, 10> kHeavenStems = {
    "甲", "乙", "丙", "丁", "戊", "己", "庚", "辛", "壬", "癸"};
inline constexpr std::array<std::string_view, 12> kEarthBranches = {
    "子", "丑", "寅", "卯", "辰", "巳", "午", "未", "申", "酉", "戌", "亥"};

/// 六十甲子（甲子…癸亥）。
const std::array<std::string_view, 60>& sixty_jia_zi();

/// 三奇六仪飞布顺序（不含甲）。
inline constexpr std::array<std::string_view, 9> kSixYiAndThreeQi = {
    "戊", "己", "庚", "辛", "壬", "癸", "丁", "丙", "乙"};

/// 六仪表（1-based，下标 0 为空）。
inline constexpr std::array<std::string_view, 10> kLiuYi = {
    "", "戊", "己", "庚", "辛", "壬", "癸", "丁", "丙", "乙"};

// ── 山向 ──────────────────────────────────────────────────────────────────
inline constexpr std::array<int, 24> kMountainJu = {
    -7, -2, -1, -9, -7, -6, -5, -6, -5, 4, 1, 2, 3, 8, 9, 1, 3, 4, 5, 4, 5, -6, -9, -8};
inline constexpr std::array<int, 24> kMountainBranchIndex = {
    1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 0, 0};
inline constexpr std::array<int, 24> kMountainSha = {
    11, 3, 3, 3, 5, 5, 5, 6, 6, 6, 4, 4, 4, 2, 2, 2, 8, 8, 8, 9, 9, 9, 11, 11};

// ── 穿壬 ──────────────────────────────────────────────────────────────────
inline constexpr std::array<int, 24> kTermToMoonGeneral = {
    1, 1, 0, 0, 11, 11, 10, 10, 9, 9, 8, 8, 7, 7, 6, 6, 5, 5, 4, 4, 3, 3, 2, 2};

inline constexpr std::array<std::string_view, 12> kHeavenGenerals = {
    "贵人", "腾蛇", "朱雀", "六合", "勾陈", "青龙",
    "天空", "白虎", "太常", "玄武", "太阴", "天后"};
inline constexpr std::array<std::string_view, 12> kHeavenGeneralAbbr = {
    "贵", "腾", "朱", "六", "勾", "青", "空", "白", "常", "玄", "阴", "后"};

// ── 九宫 / 环 ─────────────────────────────────────────────────────────────
inline constexpr std::array<int, 8> kLuoShuRing = {1, 8, 3, 4, 9, 2, 7, 6};
inline constexpr std::array<int, 9> kRingToPalaceIndex = {0, 1, 8, 3, 4, 9, 2, 7, 6};
/// 宫号 → 环位（下标 1–9；中宫 5 与坤 2 都映射 6）。
inline constexpr std::array<int, 10> kPalaceToRingIndex = {0, 1, 6, 3, 4, 6, 8, 7, 2, 5};
inline constexpr std::array<int, 4> kHorseStart = {2, 11, 8, 5};
inline constexpr std::array<int, 12> kBranchToPalaceByIndex = {1, 8, 8, 3, 4, 4, 9, 2, 2, 7, 6, 6};

// ── 引擎四害 / 门迫 ───────────────────────────────────────────────────────
inline constexpr std::array<std::string_view, 9> kGateAbbr = {
    "", "休", "生", "伤", "杜", "景", "死", "惊", "开"};
inline constexpr std::array<std::string_view, 9> kGateFull = {
    "", "休门", "生门", "伤门", "杜门", "景门", "死门", "惊门", "开门"};
inline constexpr std::array<std::string_view, 9> kStarAbbr = {
    "", "蓬", "任", "冲", "辅", "英", "芮", "柱", "心"};
inline constexpr std::array<std::string_view, 9> kStarFull = {
    "", "天蓬", "天任", "天冲", "天辅", "天英", "天芮", "天柱", "天心"};
inline constexpr std::array<std::string_view, 9> kDeityAbbrYang = {
    "", "符", "蛇", "阴", "六", "白", "玄", "地", "天"};
inline constexpr std::array<std::string_view, 9> kDeityAbbrYin = {
    "", "符", "天", "地", "玄", "白", "六", "阴", "蛇"};

// ── 外圈 ──────────────────────────────────────────────────────────────────
inline constexpr std::array<std::string_view, 12> kTwelveGenerals = {
    "青龙", "明堂", "天刑", "朱雀", "金匮", "天德",
    "白虎", "玉堂", "天牢", "玄武", "司命", "勾陈"};
inline constexpr std::array<int, 12> kTwelveGeneralsStartPalace = {
    9, 11, 1, 3, 5, 7, 9, 11, 1, 3, 5, 7};

inline constexpr std::array<std::string_view, 24> kTerms = {
    "冬至", "小寒", "大寒", "立春", "雨水", "惊蛰", "春分", "清明",
    "谷雨", "立夏", "小满", "芒种", "夏至", "小暑", "大暑", "立秋",
    "处暑", "白露", "秋分", "寒露", "霜降", "立冬", "小雪", "大雪"};

inline constexpr std::array<std::string_view, 13> kLunarMonthNames = {
    "", "正月", "二月", "三月", "四月", "五月", "六月",
    "七月", "八月", "九月", "十月", "十一月", "腊月"};
inline constexpr std::array<std::string_view, 31> kLunarDayNames = {
    "", "初一", "初二", "初三", "初四", "初五", "初六", "初七", "初八", "初九", "初十",
    "十一", "十二", "十三", "十四", "十五", "十六", "十七", "十八", "十九", "二十",
    "廿一", "廿二", "廿三", "廿四", "廿五", "廿六", "廿七", "廿八", "廿九", "三十"};

inline constexpr std::array<int, 12> kSixHarmony = {1, 0, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2};
inline constexpr std::array<std::string_view, 12> kMoonGeneralFull = {
    "神后子", "大吉丑", "功曹寅", "太冲卯", "天罡辰", "太乙巳",
    "胜光午", "小吉未", "传送申", "从魁酉", "河魁戌", "登明亥"};
inline constexpr std::array<std::string_view, 12> kTwelveDuty = {
    "建", "除", "满", "平", "定", "执", "破", "危", "成", "收", "开", "闭"};

inline constexpr std::array<std::string_view, 12> kXuanNvTwelveWords = {
    "进", "曲", "狱", "丰", "空", "泣", "欹", "劫", "散", "破", "灵", "吾"};
inline constexpr std::array<std::string_view, 4> kXuanNvFourWords = {"雷", "火", "风", "豹"};
inline constexpr std::array<int, 4> kFourCornerPalaces = {4, 2, 6, 8};

// ── 二十四山 ──────────────────────────────────────────────────────────────
inline constexpr std::array<std::string_view, 24> kTwentyFourMountains = {
    "丁山癸向", "未山丑向", "坤山艮向", "申山寅向",
    "庚山甲向", "酉山卯向", "辛山乙向", "戌山辰向",
    "乾山巽向", "亥山巳向", "壬山丙向", "子山午向",
    "癸山丁向", "丑山未向", "艮山坤向", "寅山申向",
    "甲山庚向", "卯山酉向", "乙山辛向", "辰山戌向",
    "巽山乾向", "巳山亥向", "丙山壬向", "午山子向"};

// ── 命理 ──────────────────────────────────────────────────────────────────
inline constexpr std::array<std::string_view, 10> kTenGodsFull = {
    "比肩", "劫财", "食神", "伤官", "偏财", "正财", "七杀", "正官", "偏印", "正印"};
inline constexpr std::array<std::string_view, 12> kTwelveStages = {
    "长生", "沐浴", "冠带", "临官", "帝旺", "衰", "病", "死", "墓", "绝", "胎", "养"};

inline constexpr std::array<std::string_view, 19> kCustomJuOptions = {
    "自动",
    "阴9", "阴8", "阴7", "阴6", "阴5", "阴4", "阴3", "阴2", "阴1",
    "阳1", "阳2", "阳3", "阳4", "阳5", "阳6", "阳7", "阳8", "阳9"};

// ── 查询函数 ──────────────────────────────────────────────────────────────
/// 天干名称；索引 0–9，越界返回空。
std::string_view heaven_stem(int index);
/// 地支名称；索引 0–11，越界返回空。
std::string_view earth_branch(int index);
/// 节气名称；索引 0=冬至…23=大雪，越界返回空。
std::string_view term_name(int index);
/// 农历月名；1–12，12 为「腊月」。
std::string_view lunar_month_name(int month);  ///< 1–12；12 为「腊月」
/// 农历日名；1–30。
std::string_view lunar_day_name(int day);      ///< 1–30

/// 天干姓名 -> 索引；未知返回 -1。
int gan_index(std::string_view gan);  ///< 0–9；未知 -1
/// 地支姓名 -> 索引；未知返回 -1。
int zhi_index(std::string_view zhi);  ///< 0–11；未知 -1
/// 地支所在九宫（1–9）。
int palace_of_branch(std::string_view zhi);
/// 天乙/玉堂贵人起支索引。
int noble_branch_index(std::string_view day_stem, bool is_yang_noble);
/// 天乙贵人起支索引（按天干查 lodge）。
int lodge_branch_index(std::string_view stem);
/// 伏吟击刑对应的天干。
std::string_view fu_yin_xing_of(std::string_view zhi);
/// 天干击刑宫（1–9）；无则 0。
int xing_palace_of(std::string_view gan);
/// 天干入墓宫（1–9）；无则 0。
int mu_palace_of(std::string_view gan);

/// 宫号 -> 八卦名。
std::string_view palace_trigram(int palace);
/// 宫号 -> 五行名。
std::string_view palace_element(int palace);
/// 宫号 -> 九宫网格坐标（行, 列）。
std::pair<int, int> palace_grid_position(int palace);
/// 先天宫 -> 后天宫。
int xian_tian_palace(int palace);
/// 后天宫 -> 先天宫。
int hou_tian_palace(int palace);

/// 八神简称 -> 全名。
std::string_view deity_full_name(std::string_view abbr);
/// 八门简称 -> 全名。
std::string_view gate_full_name(std::string_view abbr);
/// 九星简称 -> 全名。
std::string_view star_full_name(std::string_view abbr);
/// 十神全名 -> 简称。
std::string_view ten_god_abbr(std::string_view full);
// 由简称/全称解析为规范全称；找不到时原样返回。
std::string ten_god_full(std::string_view abbr);

/// 八门是否落门迫宫。
bool is_gate_po(std::string_view gate, int palace);
/// 八门是否与该宫相冲（引擎口径）。
bool is_gate_conflict(std::string_view gate, int palace);  ///< 引擎口径

/// 驿马标记 id；空串表示无。
std::string ma_marker_id(int palace);  ///< 空串表示无
/// 空亡标记 id；0 表示无。
int kong_marker_id(int palace);        ///< 0 表示无

}  // namespace qimen::names
