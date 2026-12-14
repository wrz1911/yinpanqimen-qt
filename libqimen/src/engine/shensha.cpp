#include "qimen/engine/shensha.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "tyme/bazi/bazi_shensha.h"

namespace qimen {

std::array<std::vector<std::string>, 6> compute_shensha(
    const std::vector<BaziPillar>& pillars, const std::string& gender,
    const std::optional<std::string>& yun_gz, const std::optional<std::string>& ln_gz) {
    std::vector<tyme::bazi::shensha::Pillar> input;
    input.reserve(pillars.size());
    for (const auto& pillar : pillars) {
        input.push_back(tyme::bazi::shensha::Pillar{pillar.gan, pillar.zhi, pillar.gz,
                                                    pillar.na_yin});
    }
    std::optional<std::string_view> yun;
    std::optional<std::string_view> ln;
    if (yun_gz && !yun_gz->empty()) yun = *yun_gz;
    if (ln_gz && !ln_gz->empty()) ln = *ln_gz;
    return tyme::bazi::shensha::compute(input, gender, yun, ln);
}

}  // namespace qimen
