#include "qimen/engine/jinkou_shensha.h"

#include <iterator>
#include <array>
#include <string>
#include <string_view>
#include <vector>

#include "qimen/constants/names.h"

namespace qimen {

namespace {

template <std::size_t N>
void add(std::array<std::string, N>& arr, int index, std::string_view name) {
    if (index < 0 || static_cast<std::size_t>(index) >= N) return;
    arr[static_cast<std::size_t>(index)] += " ";
    arr[static_cast<std::size_t>(index)] += name;
}

int pick(std::initializer_list<int> table, int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= table.size()) return -1;
    auto it = table.begin();
    std::advance(it, index);
    return *it;
}

}  // namespace

JinKouShenShaResult compute_jinkou_shensha(int yue, int gz_day,
                                           const std::array<int, 5>& gan,
                                           const std::array<int, 5>& zhi,
                                           const std::array<int, 5>& kg,
                                           const std::array<int, 5>& kz,
                                           const std::string& y_gan,
                                           const std::string& m_gan,
                                           const std::string& d_gan,
                                           const std::string& h_gan) {
    JinKouShenShaResult result;
    auto& s10 = result.shen10;
    auto& s12 = result.shen12;

    add(s10, pick({-1, 6, 3, -1, 8, 7, -1, 0, 9, -1, 2, 1}, yue), "天德");
    add(s12, pick({5, -1, -1, 8, -1, -1, 11, -1, -1, 2, -1, -1}, yue), "天德");
    add(s10, pick({-1, 1, 8, -1, 3, 2, -1, 5, 4, -1, 7, 6}, yue), "天德合");
    add(s12, pick({8, -1, -1, 5, -1, -1, 2, -1, -1, 11, -1, -1}, yue), "天德合");
    add(s10, pick({3, 1, 7, 5, 3, 1, 7, 5, 3, 1, 7, 5}, yue), "月德合");
    add(s10, pick({8, 6, 2, 0, 8, 6, 2, 0, 8, 6, 2, 0}, yue), "月德");
    add(s12, pick({11, 5, 8, 11, 3, 6, 9, 7, 4, 7, 10, 1}, yue), "往亡");
    add(s12, pick({2, 3, 10, 5, 6, 7, 8, 9, 4, 11, 0, 1}, yue), "飞廉");
    add(s12, yue % 6, "生气");
    add(s12, (yue % 6) + 6, "死气");
    add(s12, (yue + 11) % 12, "天医");
    add(s12, (yue + 4) % 12, "地医");
    add(s12, pick({2, 4, 6, 8, 10, 0, 2, 4, 6, 8, 10, 0}, yue), "天马");
    add(s12, pick({11, 6, 1, 8, 3, 10, 5, 0, 7, 2, 9, 4}, yue), "灭门");

    const int ji4 = ((zhi[2] + 1) % 12) / 3;
    add(s12, (yue + 8) % 12, "天喜");
    add(s12, pick({6, 9, 0, 3}, ji4), "丧车");
    add(s12, pick({10, 1, 4, 7}, ji4), "三丘");
    add(s12, pick({4, 7, 10, 1}, ji4), "四墓");
    add(s12, pick({0, 9, 6, 3}, ji4), "天鬼");

    add(s12, (zhi[1] + 10) % 12, "吊客");
    add(s12, (zhi[1] + 2) % 12, "丧门");
    add(s12, (zhi[1] + 11) % 12, "病符");
    add(s12, (16 - zhi[1]) % 12, "被头");

    const std::vector<std::vector<int>> lu_dao = {
        {3}, {4}, {6}, {7, 5}, {6}, {7, 5}, {9}, {10}, {0}, {1}};
    if (gan[1] >= 0 && gan[1] < 10) {
        for (int b : lu_dao[static_cast<std::size_t>(gan[1])]) add(s12, b, "禄倒");
    }
    add(s12, pick({3, 0, 9, 6, 3, 0, 9, 6, 3, 0, 9, 6}, zhi[1]), "马倒");

    const int jie_sha = pick({5, 2, 11, 8, 5, 2, 11, 8, 5, 2, 11, 8}, zhi[3]);
    add(s12, jie_sha, "劫煞");
    add(s12, (jie_sha + 5) % 12, "地煞");
    add(s12, (jie_sha + 6) % 12, "望门");
    add(s12, pick({2, 11, 8, 5}, zhi[3] % 4), "日马");
    add(s12, (zhi[3] + 1) % 12, "天罗");
    add(s12, (zhi[3] + 7) % 12, "地网");

    const std::vector<std::vector<int>> wu_gui = {
        {5, 6, 7}, {2, 3}, {0, 1}, {10, 11}, {8, 9},
        {5, 6, 7}, {2, 3}, {0, 1}, {10, 11}, {8, 9}};
    if (gan[3] >= 0 && gan[3] < 10) {
        for (int b : wu_gui[static_cast<std::size_t>(gan[3])]) add(s12, b, "五鬼");
    }
    const std::vector<std::vector<int>> jie_ming = {
        {8, 9}, {6, 7}, {4, 5}, {2, 3}, {0, 1},
        {8, 9}, {6, 7}, {4, 5}, {2, 3}, {0, 1}};
    if (gan[3] >= 0 && gan[3] < 10) {
        for (int b : jie_ming[static_cast<std::size_t>(gan[3])]) add(s12, b, "截命");
    }

    const int jie_lu = pick({9, 7, 5, 3, 1, 9, 7, 5, 3, 1}, gan[3]);
    add(s12, jie_lu - 1, "截路");
    add(s12, jie_lu, "截路");
    add(s12, pick({5, 6, 3, 2, 1, 6, 7, 8, 9, 10}, gan[3]), "飞符");

    const int xun = (gz_day % 60) / 10;
    const int sk = pick({5, 6, 4, 5, 6, 4}, xun);
    if (sk == 5) {
        add(s12, 11, "四空");
        add(s12, 0, "四空");
        add(s10, 9, "四空");
        add(s10, 8, "四空");
    } else if (sk == 4) {
        add(s12, 8, "四空");
        add(s12, 9, "四空");
        add(s10, 6, "四空");
        add(s10, 7, "四空");
    }
    const int xun_kong = pick({10, 8, 6, 4, 2, 0}, xun);
    add(s12, xun_kong, "旬空");
    add(s12, xun_kong + 1, "旬空");

    const int dgz = ((gz_day % 12) + 12) % 12;
    add(s12, pick({2, 11, 8, 5, 2, 11, 8, 5, 2, 11, 8, 5}, dgz), "驿马");
    add(s12, pick({9, 6, 3, 0, 9, 6, 3, 0, 9, 6, 3, 0}, dgz), "桃花");
    add(s12, pick({7, 6, 5, 4, 3, 2, 1, 0, 11, 10, 9, 8}, dgz), "六害");
    add(s12, pick({9, 4, 11, 6, 1, 8, 3, 10, 5, 0, 7, 2}, dgz), "相破");
    add(s12, pick({5, -1, 9, 8, -1, 0, -1, -1, 3, 2, -1, 6}, dgz), "四绝");
    add(s12, (dgz + 6) % 12, "六冲");
    add(s10, 0, "六甲");
    add(s10, 3, "六丁");

    auto& ss4 = result.shen_shi4;
    ss4[1] = s10[static_cast<std::size_t>(kg[1])];
    ss4[4] = s12[static_cast<std::size_t>(kz[4])];
    for (int i = 2; i < 4; ++i) {
        ss4[static_cast<std::size_t>(i)] =
            s10[static_cast<std::size_t>(kg[i])] + s12[static_cast<std::size_t>(kz[i])];
        if (kg[i] == pick({0, 4, 0, 4}, ji4) && kz[i] == pick({0, 2, 6, 8}, ji4)) {
            ss4[static_cast<std::size_t>(i)] += " 天赦";
        }
    }
    if (kg[1] == pick({0, 4, 0, 4}, ji4) && kz[4] == pick({0, 2, 6, 8}, ji4)) {
        ss4[4] += " 天赦";
    }
    for (int i = 1; i <= 4; ++i) {
        auto& s = ss4[static_cast<std::size_t>(i)];
        while (!s.empty() && s.front() == ' ') s.erase(s.begin());
        while (!s.empty() && s.back() == ' ') s.pop_back();
    }

    const std::array<std::string, 7> gan_set = {
        y_gan, m_gan, d_gan, h_gan,
        std::string(names::kHeavenStems[static_cast<std::size_t>(kg[1] % 10)]),
        std::string(names::kHeavenStems[static_cast<std::size_t>(kg[2] % 10)]),
        std::string(names::kHeavenStems[static_cast<std::size_t>(kg[3] % 10)])};
    auto has = [&](std::string_view g) {
        for (const auto& x : gan_set) if (x == g) return true;
        return false;
    };
    if (has("甲") && has("戊") && has("庚")) ss4[1] += " 天三奇";
    if (has("乙") && has("丙") && has("丁")) ss4[1] += " 地三奇";
    if (has("壬") && has("癸") && has("辛")) ss4[1] += " 人三奇";

    result.si_sh = sk == 5 ? "亥子壬癸" : (sk == 4 ? "申酉庚辛" : "");
    return result;
}

}  // namespace qimen
