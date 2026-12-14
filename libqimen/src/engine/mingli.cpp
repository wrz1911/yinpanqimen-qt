#include "qimen/engine/mingli.h"

#include <array>
#include <string>
#include <string_view>

#include "qimen/constants/names.h"
#include "qimen/engine/bazi.h"
#include "qimen/engine/chart_engine.h"
#include "qimen/utf8.h"

namespace qimen {

namespace {
constexpr std::array<std::string_view, 12> kZodiac = {
    "鼠", "牛", "虎", "兔", "龙", "蛇", "马", "羊", "猴", "鸡", "狗", "猪"};
}

std::string xun_kong_of(std::string_view gz) {
    if (utf8::count(gz) < 2) return {};
    const std::string g = utf8::first(gz);
    const std::string z = utf8::at_str(gz, 1);
    const int gi = names::gan_index(g);
    const int zi = names::zhi_index(z);
    if (gi < 0 || zi < 0) return {};
    const int b = ((zi + (10 - (gi + 1))) % 12 + 12) % 12;
    return std::string(names::kEarthBranches[static_cast<std::size_t>((b + 1) % 12)]) +
           std::string(names::kEarthBranches[static_cast<std::size_t>((b + 2) % 12)]);
}

std::expected<MingLiResult, std::string> compute_mingli(const MingLiRequest& request) {
    ChartRequest qr_req;
    qr_req.year = request.year;
    qr_req.month = request.month;
    qr_req.day = request.day;
    qr_req.hour = request.hour;
    qr_req.minute = request.minute;
    qr_req.pan_type = PanType::Shi;
    const auto qr = compute_chart(qr_req);
    if (!qr) return std::unexpected(qr.error());

    BaZiRequest bazi_req;
    bazi_req.year = request.year;
    bazi_req.month = request.month;
    bazi_req.day = request.day;
    bazi_req.hour = request.hour;
    bazi_req.minute = request.minute;
    bazi_req.gender = request.gender;
    bazi_req.name = request.name;
    bazi_req.now_year = request.now_year;

    MingLiResult out;
    out.qr = *qr;
    const auto bz_full = compute_bazi(bazi_req);
    if (bz_full) {
        out.bz_full = *bz_full;
        out.bz = compute_dayun_from_chart(*bz_full, bazi_req);
    }
    out.gender = request.gender.empty() ? "男" : request.gender;
    out.name = request.name.empty() ? "未知" : request.name;

    out.si_zhu = {qr->si_zhu.year.gan_zhi, qr->si_zhu.month.gan_zhi,
                  qr->si_zhu.day.gan_zhi, qr->si_zhu.hour.gan_zhi};
    for (std::size_t i = 0; i < out.si_zhu.size(); ++i) {
        out.kong[i] = xun_kong_of(out.si_zhu[i]);
    }

    const std::string& year_gz = out.si_zhu[pillar_slot_index(PillarSlot::Year)];
    if (utf8::count(year_gz) > 1) {
        const int zi = names::zhi_index(utf8::at_str(year_gz, 1));
        if (zi >= 0) out.sheng_xiao = std::string(kZodiac[static_cast<std::size_t>(zi)]);
    }
    out.yue_jiang = qr->yue_jiang;
    out.ju_label = qr->ju_label;
    out.ring_kind = "none";
    out.yun_idx = out.bz_full ? out.bz_full->cur_yun : 0;
    return out;
}

}  // namespace qimen
