#include "tyme/tyme.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <format>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace tyme {

    const std::array<std::string_view, 9> LegalHoliday::NAMES = {
        "元旦", "春节", "清明节", "劳动节", "端午节", "中秋节", "国庆节", "国庆中秋", "抗战胜利日"
    };

    std::string LegalHoliday::DATA = "2001122900+032001123000+022002010110+002002010210-012002010310-022002020901+032002021001+022002021211+002002021311-012002021411-022002021511-032002021611-042002021711-052002021811-062002042703+042002042803+032002050113+002002050213-012002050313-022002050413-032002050513-042002050613-052002050713-062002092806+032002092906+022002100116+002002100216-012002100316-022002100416-032002100516-042002100616-052002100716-062003010110+002003020111+002003020211-012003020311-022003020411-032003020511-042003020611-052003020711-062003020801-072003020901-082003042603+052003042703+042003050113+002003050213-012003050313-022003050413-032003050513-042003050613-052003050713-062003092706+042003092806+032003100116+002003100216-012003100316-022003100416-032003100516-042003100616-052003100716-062004010110+002004011701+052004011801+042004012211+002004012311-012004012411-022004012511-032004012611-042004012711-052004012811-062004050113+002004050213-012004050313-022004050413-032004050513-042004050613-052004050713-062004050803-072004050903-082004100116+002004100216-012004100316-022004100416-032004100516-042004100616-052004100716-062004100906-082004101006-092005010110+002005010210-012005010310-022005020501+042005020601+032005020911+002005021011-012005021111-022005021211-032005021311-042005021411-052005021511-062005043003+012005050113+002005050213-012005050313-022005050413-032005050513-042005050613-052005050713-062005050803-072005100116+002005100216-012005100316-022005100416-032005100516-042005100616-052005100716-062005100806-072005100906-082005123100+012006010110+002006010210-012006010310-022006012801+012006012911+002006013011-012006013111-022006020111-032006020211-042006020311-052006020411-062006020501-072006042903+022006043003+012006050113+002006050213-012006050313-022006050413-032006050513-042006050613-052006050713-062006093006+012006100116+002006100216-012006100316-022006100416-032006100516-042006100616-052006100716-062006100806-072006123000+022006123100+012007010110+002007010210-012007010310-022007021701+012007021811+002007021911-012007022011-022007022111-032007022211-042007022311-052007022411-062007022501-072007042803+032007042903+022007050113+002007050213-012007050313-022007050413-032007050513-042007050613-052007050713-062007092906+022007093006+012007100116+002007100216-012007100316-022007100416-032007100516-042007100616-052007100716-062007122900+032007123010+022007123110+012008010110+002008020201+042008020301+032008020611+002008020711-012008020811-022008020911-032008021011-042008021111-052008021211-062008040412+002008040512-012008040612-022008050113+002008050213-012008050313-022008050403-032008060714+012008060814+002008060914-012008091315+012008091415+002008091515-012008092706+042008092806+032008092916+022008093016+012008100116+002008100216-012008100316-022008100416-032008100516-042009010110+002009010210-012009010310-022009010400-032009012401+012009012511+002009012611-012009012711-022009012811-032009012911-042009013011-052009013111-062009020101-072009040412+002009040512-012009040612-022009050113+002009050213-012009050313-022009052814+002009052914-012009053014-022009053104-032009092706+042009100116+002009100216-012009100316-022009100416-032009100515-022009100615-032009100715-042009100815-052009101005-072010010110+002010010210-012010010310-022010021311+002010021411-012010021511-022010021611-032010021711-042010021811-052010021911-062010022001-072010022101-082010040312+022010040412+012010040512+002010050113+002010050213-012010050313-022010061204+042010061304+032010061414+022010061514+012010061614+002010091905+032010092215+002010092315-012010092415-022010092505-032010092606+052010100116+002010100216-012010100316-022010100416-032010100516-042010100616-052010100716-062010100906-082011010110+002011010210-012011010310-022011013001+042011020211+012011020311+002011020411-012011020511-022011020611-032011020711-042011020811-052011021201-092011040202+032011040312+022011040412+012011040512+002011043013+012011050113+002011050213-012011060414+022011060514+012011060614+002011091015+022011091115+012011091215+002011100116+002011100216-012011100316-022011100416-032011100516-042011100616-052011100716-062011100806-072011100906-082011123100+012012010110+002012010210-012012010310-022012012101+022012012211+012012012311+002012012411-012012012511-022012012611-032012012711-042012012811-052012012901-062012033102+042012040102+032012040212+022012040312+012012040412+002012042803+032012042913+022012043013+012012050113+002012050203-012012062214+012012062314+002012062414-012012092905+012012093015+002012100116+002012100216-012012100316-022012100416-032012100516-042012100616-052012100716-062012100806-072013010110+002013010210-012013010310-022013010500-042013010600-052013020911+012013021011+002013021111-012013021211-022013021311-032013021411-042013021511-052013021601-062013021701-072013040412+002013040512-012013040612-022013042703+042013042803+032013042913+022013043013+012013050113+002013060804+042013060904+032013061014+022013061114+012013061214+002013091915+002013092015-012013092115-022013092205-032013092906+022013100116+002013100216-012013100316-022013100416-032013100516-042013100616-052013100716-062014010110+002014012601+052014013111+002014020111-012014020211-022014020311-032014020411-042014020511-052014020611-062014020801-082014040512+002014040612-012014040712-022014050113+002014050213-012014050313-022014050403-032014053114+022014060114+012014060214+002014090615+022014090715+012014090815+002014092806+032014100116+002014100216-012014100316-022014100416+002014100516-042014100616-052014100716-062014101106-102015010110+002015010210-012015010310-022015010400-032015021501+042015021811+012015021911+002015022011-012015022111-022015022211-032015022311-042015022411-052015022801-092015040412+012015040512+002015040612-012015050113+002015050213-012015050313-022015062014+002015062114-012015062214-022015090318+002015090418-012015090518-022015090608-032015092615+012015092715+002015100116+002015100216-012015100316-022015100416+002015100516-042015100616-052015100716-062015101006-092016010110+002016010210-012016010310-022016020601+022016020711+012016020811+002016020911-012016021011-022016021111-032016021211-042016021311-052016021401-062016040212+022016040312+012016040412+002016043013+012016050113+002016050213-012016060914+002016061014-012016061114-022016061204-032016091515+002016091615-012016091715-022016091805-032016100116+002016100216-012016100316-022016100416-032016100516-042016100616-052016100716-062016100806-072016100906-082016123110+012017010110+002017010210-012017012201+062017012711+012017012811+002017012911-012017013011-022017013111-032017020111-042017020211-052017020401-072017040102+032017040212+022017040312+012017040412+002017042913+022017043013+012017050113+002017052704+032017052814+022017052914+012017053014+002017093006+012017100116+002017100216-012017100316-022017100415+002017100516-042017100616-052017100716-062017100816-072017123010+022017123110+012018010110+002018021101+052018021511+012018021611+002018021711-012018021811-022018021911-032018022011-042018022111-052018022401-082018040512+002018040612-012018040712-022018040802-032018042803+032018042913+022018043013+012018050113+002018061614+022018061714+012018061814+002018092215+022018092315+012018092415+002018092906+022018093006+012018100116+002018100216-012018100316-022018100416-032018100516-042018100616-052018100716-062018122900+032018123010+022018123110+012019010110+002019020201+032019020301+022019020411+012019020511+002019020611-012019020711-022019020811-032019020911-042019021011-052019040512+002019040612-012019040712-022019042803+032019050113+002019050213-012019050313-022019050413-032019050503-042019060714+002019060814-012019060914-022019091315+002019091415-012019091515-022019092906+022019100116+002019100216-012019100316-022019100416-032019100516-042019100616-052019100716-062019101206-112020010110+002020011901+062020012411+012020012511+002020012611-012020012711-022020012811-032020012911-042020013011-052020013111-062020020111-072020020211-082020040412+002020040512-012020040612-022020042603+052020050113+002020050213-012020050313-022020050413-032020050513-042020050903-082020062514+002020062614-012020062714-022020062804-032020092707+042020100117+002020100216-012020100316-022020100416-032020100516-042020100616-052020100716-062020100816-072020101006-092021010110+002021010210-012021010310-022021020701+052021021111+012021021211+002021021311-012021021411-022021021511-032021021611-042021021711-052021022001-082021040312+012021040412+002021040512-012021042503+062021050113+002021050213-012021050313-022021050413-032021050513-042021050803-072021061214+022021061314+012021061414+002021091805+032021091915+022021092015+012021092115+002021092606+052021100116+002021100216-012021100316-022021100416-032021100516-042021100616-052021100716-062021100906-082022010110+002022010210-012022010310-022022012901+032022013001+022022013111+012022020111+002022020211-012022020311-022022020411-032022020511-042022020611-052022040202+032022040312+022022040412+012022040512+002022042403+072022043013+012022050113+002022050213-012022050313-022022050413-032022050703-062022060314+002022060414-012022060514-022022091015+002022091115-012022091215-022022100116+002022100216-012022100316-022022100416-032022100516-042022100616-052022100716-062022100806-072022100906-082022123110+012023010110+002023010210-012023012111+012023012211+002023012311-012023012411-022023012511-032023012611-042023012711-052023012801-062023012901-072023040512+002023042303+082023042913+022023043013+012023050113+002023050213-012023050313-022023050603-052023062214+002023062314-012023062414-022023062504-032023092915+002023093016+012023100116+002023100216-012023100316-022023100416-032023100516-042023100616-052023100706-062023100806-072023123010+022023123110+012024010110+002024020401+062024021011+002024021111-012024021211-022024021311-032024021411-042024021511-052024021611-062024021711-072024021801-082024040412+002024040512-012024040612-022024040702-032024042803+032024050113+002024050213-012024050313-022024050413-032024050513-042024051103-102024060814+022024060914+012024061014+002024091405+032024091515+022024091615+012024091715+002024092906+022024100116+002024100216-012024100316-022024100416-032024100516-042024100616-052024100716-062024101206-112025010110+002025012601+032025012811+012025012911+002025013011-012025013111-022025020111-032025020211-032025020311-042025020411-052025020801-092025040412+002025040512-012025040612-022025042703+042025050113+002025050213-012025050313-022025050413-032025050513-042025053114+002025060114-012025060214-022025092807+032025100117+002025100217-012025100317-022025100417-032025100517-042025100617-052025100717-062025100817-072025101107-102026010110+002026010210-012026010310-022026010400-032026021401+032026021511+022026021611+012026021711+002026021811-012026021911-022026022011-032026022111-042026022211-052026022311-062026022801-112026040412+012026040512+002026040612-012026050113+002026050213-012026050313-022026050413-032026050513-042026050903-082026061914+002026062014-012026062114-022026092006+112026092515+002026092615-012026092715-022026100116+002026100216-012026100316-022026100416-032026100516-042026100616-052026100716-062026101006-092027010110+002027010210-012027010310-022027013101+062027020511+012027020611+002027020711-012027020811-022027020911-032027021011-042027021111-052027021211-062027021311-072027021401-082027040312+022027040412+012027040512+002027050113+002027050213-012027050313-022027050413-032027050513-042027050803-072027060914+002027091515+002027092606+052027100116+002027100216-012027100316-022027100416-032027100516-042027100616-052027100716-062027100906-08";

    namespace {

    bool is_holiday_record(const std::string_view record) {
        if (record.size() != 13) return false;
        for (std::size_t i = 0; i < 8; ++i) {
            if (record[i] < '0' || record[i] > '9') return false;
        }
        if (record[8] < '0' || record[8] > '1' || record[9] < '0' || record[9] > '8') return false;
        if (record[10] != '+' && record[10] != '-') return false;
        return record[11] >= '0' && record[11] <= '9' &&
               record[12] >= '0' && record[12] <= '9';
    }

    std::vector<std::string> holiday_records_for_year(const int year) {
        const std::string year_text = std::format("{:04}", year);
        std::vector<std::string> records;
        for (std::size_t pos = 0; pos + 13 <= LegalHoliday::DATA.size(); pos += 13) {
            if (LegalHoliday::DATA.compare(pos, 4, year_text) == 0 &&
                is_holiday_record(std::string_view(LegalHoliday::DATA).substr(pos, 13))) {
                records.push_back(LegalHoliday::DATA.substr(pos, 13));
            }
        }
        return records;
    }

    }  // namespace

    SolarDay LegalHoliday::compute_target(const std::string &data) const {
        const int offset = std::stoi(data.substr(data.length()-2));
        return day.next('-' == data[10] ? -offset : offset);
    }

    std::optional<LegalHoliday> LegalHoliday::from_ymd(const int year, const int month, const int day) {
        const std::string key = std::format("{:04}{:02}{:02}", year, month, day);
        for (std::size_t pos = 0; pos + 13 <= DATA.size(); pos += 13) {
            if (DATA.compare(pos, 8, key) == 0 &&
                is_holiday_record(std::string_view(DATA).substr(pos, 13))) {
                return LegalHoliday(year, month, day, DATA.substr(pos, 13));
            }
        }
        return std::nullopt;
    }

    SolarDay LegalHoliday::get_day() const {
        return day;
    }

    SolarDay LegalHoliday::get_target() const {
        return target;
    }

    bool LegalHoliday::is_work() const {
        return work;
    }

    std::string LegalHoliday::get_name() const {
        return name;
    }

    std::string LegalHoliday::to_string() const {
        return day.to_string() + " " + name + "(" + (work ? "班" : "休") + ")";
    }

    std::optional<LegalHoliday> LegalHoliday::next(int n) const {
        if (n == 0) return from_ymd(day.get_year(), day.get_month(), day.get_day());

        int year = day.get_year();
        auto records = holiday_records_for_year(year);
        const std::string today = std::format("{:04}{:02}{:02}", year, day.get_month(), day.get_day());
        auto it = std::ranges::find_if(records, [&](const std::string& record) {
            return record.rfind(today, 0) == 0;
        });
        if (it == records.end()) return std::nullopt;
        int index = static_cast<int>(it - records.begin()) + n;
        while (index >= static_cast<int>(records.size())) {
            index -= static_cast<int>(records.size());
            ++year;
            records = holiday_records_for_year(year);
            if (records.empty()) return std::nullopt;
        }
        while (index < 0) {
            --year;
            records = holiday_records_for_year(year);
            if (records.empty()) return std::nullopt;
            index += static_cast<int>(records.size());
        }
        const std::string& record = records[static_cast<std::size_t>(index)];
        return LegalHoliday(std::stoi(record.substr(0, 4)), std::stoi(record.substr(4, 2)),
                            std::stoi(record.substr(6, 2)), record);
    }

    int AbstractFestival::get_index() const {
        return index;
    }

    DayUnit AbstractFestival::get_day() const {
        return day;
    }

    std::string AbstractFestival::get_name() const {
        return event.get_name();
    }

    const std::array<std::string_view, 10> SolarFestival::NAMES = {
        "元旦", "妇女节", "植树节", "劳动节", "青年节", "儿童节", "建党节", "建军节", "教师节", "国庆节"
    };

    std::string SolarFestival::DATA = "0VV__0Ux0Xc__0Ux0Xg__0_Q0ZV__0Ux0ZY__0Ux0aV__0Ux0bV__0Uo0cV__0Ug0de__0_V0eV__0Ux";

    std::optional<SolarFestival> SolarFestival::from_index(const int year, const int index) {
        if (index < 0 || static_cast<std::size_t>(index) >= NAMES.size()) {
            return std::nullopt;
        }
        const int start = index * 8;
        const auto e = Event(std::string(NAMES[index]), "@" + DATA.substr(start, 8));
        if (year < e.get_start_year()) {
            return std::nullopt;
        }
        return SolarFestival(index, e, SolarDay::from_ymd(year, e.get_value(2), e.get_value(3)));
    }

    std::optional<SolarFestival> SolarFestival::from_ymd(const int year, const int month, const int day) {
        const SolarDay d = SolarDay::from_ymd(year, month, day);
        const int size = static_cast<int>(NAMES.size());
        for (int i = 0; i < size; i++) {
            const int start = i * 8;
            if (const auto e = Event(std::string(NAMES[i]), "@" + DATA.substr(start, 8)); d.get_year() >= e.get_start_year() && d.get_month() == e.get_value(2) && d.get_day() == e.get_value(3)) {
                return SolarFestival(i, e, d);
            }
        }
        return std::nullopt;
    }

    std::optional<SolarFestival> SolarFestival::next(const int n) const {
        const int size = static_cast<int>(NAMES.size());
        const int i = index + n;
        return from_index((day.get_year() * size + i) / size, index_of(i, size));
    }

    SolarDay SolarFestival::get_day() const {
        return SolarDay::from_ymd(day.get_year(), day.get_month(), day.get_day());
    }

    int SolarFestival::get_start_year() const {
        return event.get_start_year();
    }

    std::string SolarFestival::to_string() const {
        return get_day().to_string() + " " + get_name();
    }

    const std::array<std::string_view, 13> LunarFestival::NAMES = {
        "春节", "元宵节", "龙头节", "上巳节", "清明节", "端午节", "七夕节", "中元节", "中秋节", "重阳节", "冬至节", "腊八节", "除夕"
    };

    std::string LunarFestival::DATA = "2VV__0002Vj__0002WW__0002XX__0003b___0002ZZ__0002bb__0002bj__0002cj__0002dd__0003s___0002gc__0002hV_U000";

    std::optional<LunarFestival> LunarFestival::from_index(const int year, const int index) {
        if (index < 0 || static_cast<std::size_t>(index) >= NAMES.size()) {
            return std::nullopt;
        }
        const int start = index * 8;
        const auto e = Event(std::string(NAMES[index]), "@" + DATA.substr(start, 8));
        const EventType t = e.get_type();
        if (t == EventType::LUNAR_DAY) {
            const std::array<int, 2> m = e.get_month(year);
            const LunarDay d = LunarDay::from_ymd(m[0], m[1], e.get_value(3));
            const int offset = e.get_value(5);
            return LunarFestival(index, e, 0 == offset ? d : d.next(offset));
        }
        if (t == EventType::TERM_DAY) {
            return LunarFestival(index, e, SolarTerm::from_index(year, e.get_value(2)).get_solar_day().get_lunar_day());
        }
        return std::nullopt;
    }

    std::optional<LunarFestival> LunarFestival::from_ymd(int year, int month, int day) {
        const LunarDay d = LunarDay::from_ymd(year, month, day);
        const int size = static_cast<int>(NAMES.size());
        for (int i = 0; i < size; i++) {
            const int start = i * 8;
            const auto e = Event(std::string(NAMES[i]), "@" + DATA.substr(start, 8));
            const EventType t = e.get_type();
            if (t == EventType::LUNAR_DAY) {
                if (const int offset = e.get_value(5); 0 == offset) {
                    if (d.get_month() == e.get_value(2) && d.get_day() == e.get_value(3)) {
                        return LunarFestival(i, e, d);
                    }
                } else {
                    std::array<int, 2> m = e.get_month(d.get_year());
                    if (LunarDay next = d.next(-offset); next.get_year() == m[0] && next.get_month() == m[1] && next.get_day() == e.get_value(3)) {
                        return LunarFestival(i, e, d);
                    }
                }
            }
            if (t == EventType::TERM_DAY) {
                if (SolarTermDay term = d.get_solar_day().get_term_day(); term.get_day_index() == 0 && term.get_solar_term().get_index() == e.get_value(2) % 24) {
                    return LunarFestival(i, e, d);
                }
            }
        }
        return std::nullopt;
    }

    std::optional<LunarFestival> LunarFestival::next(const int n) const {
        const int size = static_cast<int>(NAMES.size());
        const int i = index + n;
        return from_index((day.get_year() * size + i) / size, index_of(i, size));
    }

    LunarDay LunarFestival::get_day() const {
        return LunarDay::from_ymd(day.get_year(), day.get_month(), day.get_day());
    }

    std::optional<SolarTerm> LunarFestival::get_solar_term() const {
        if (const SolarTermDay t = get_day().get_solar_day().get_term_day(); t.get_day_index() == 0) {
            return t.get_solar_term();
        }
        return std::nullopt;
    }

    std::string LunarFestival::to_string() const {
        return get_day().to_string() + " " + get_name();
    }

    const std::array<std::string_view, 5> RabByungElement::NAMES = {
        "木", "火", "土", "铁", "水"
    };

    RabByungElement RabByungElement::from_index(const int index) {
        return RabByungElement(index);
    }

    RabByungElement RabByungElement::from_name(std::string_view name) {
        return RabByungElement(name);
    }

    RabByungElement RabByungElement::next(const int n) const {
        return from_index(next_index(n));
    }

    bool RabByungElement::equals(const RabByungElement &other) const {
        return to_string() == other.to_string();
    }

    RabByungElement RabByungElement::get_reinforce() const {
        return next(1);
    }

    RabByungElement RabByungElement::get_restrain() const {
        return next(2);
    }

    RabByungElement RabByungElement::get_reinforced() const {
        return next(-1);
    }

    RabByungElement RabByungElement::get_restrained() const {
        return next(-2);
    }

    void RabByungYear::validate(const int year) {
        validate_range(year, 1027, 9999, "rab-byung year");
    }

    RabByungYear RabByungYear::from_sixty_cycle(const int rab_byung_index, const SixtyCycle& sixty_cycle) {
        return RabByungYear(rab_byung_index, sixty_cycle.get_heaven_stem().get_element().get_index(), sixty_cycle.get_earth_branch().get_zodiac().get_index());
    }

    RabByungYear RabByungYear::from_element_zodiac(const int rab_byung_index, const RabByungElement& element, const Zodiac& zodiac) {
        return RabByungYear(rab_byung_index, element.get_index(), zodiac.get_index());
    }

    RabByungYear RabByungYear::from_year(const int year) {
        validate(year);
        return from_sixty_cycle((year - 1024) / 60, SixtyCycle::from_index(year - 4));
    }

    int RabByungYear::get_rab_byung_index() const {
        return rab_byung_index;
    }

    SixtyCycle RabByungYear::get_sixty_cycle() const {
        return SixtyCycle::from_index(6 * (element_index * 2 + zodiac_index % 2) - 5 * zodiac_index);
    }

    Zodiac RabByungYear::get_zodiac() const {
        return Zodiac::from_index(zodiac_index);
    }

    RabByungElement RabByungYear::get_element() const {
        return RabByungElement::from_index(element_index);
    }

    std::string RabByungYear::get_name() const {
        int n = rab_byung_index + 1;
        std::string s;
        int pos = 0;
        while (n > 0) {
            const std::string digits[] = {"零", "一", "二", "三", "四", "五", "六", "七", "八", "九"};
            if (const int digit = n % 10; digit > 0) {
                const std::string units[] = {"", "十", "百"};
                s.insert(0, digits[digit] + units[pos]);
            } else if (!s.empty()) {
                s.insert(0, digits[digit]);
            }
            n /= 10;
            pos++;
        }
        if (s.rfind("一十", 0) == 0) {
            const std::string target = "一";
            s.erase(0, target.length());
        }
        return "第" + s + "饶迥" + get_element().to_string() + get_zodiac().to_string() + "年";
    }

    RabByungYear RabByungYear::next(const int n) const {
        return from_year(get_year() + n);
    }

    int RabByungYear::get_year() const {
        return 1024 + rab_byung_index * 60 + get_sixty_cycle().get_index();
    }

    int RabByungYear::get_leap_month() const {
        int y = 1;
        int m = 4;
        int t = 1;
        const int current_year = get_year();
        while (y < current_year) {
            const int i = m + 31 + t;
            y += 2;
            m = i - 23;
            if (i > 35) {
                y += 1;
                m -= 12;
            }
            t = 1 - t;
        }
        return y == current_year ? m : 0;
    }

    SolarYear RabByungYear::get_solar_year() const {
        return SolarYear::from_year(get_year());
    }

    int RabByungYear::get_month_count() const {
        return get_leap_month() < 1 ? 12 : 13;
    }

    RabByungMonth RabByungYear::get_first_month() const {
        return RabByungMonth(get_year(), 1);
    }

    std::vector<RabByungMonth> RabByungYear::get_months() const {
        auto l = std::vector<RabByungMonth>();
        const int leap_month = get_leap_month();
        const int y = get_year();
        for (int i = 1; i < 13; i++) {
            l.emplace_back(y, i);
            if (i == leap_month) {
                l.emplace_back(y, -i);
            }
        }
        return l;
    }

    std::map<int, std::vector<int>> RabByungMonth::DAYS = std::map<int, std::vector<int>>();

    const std::vector<std::string> RabByungMonth::ALIAS = {
        "神变月", "苦行月", "具香月", "萨嘎月", "作净月", "明净月", "具醉月", "具贤月", "天降月", "持众月", "庄严月", "满意月"
    };

    void RabByungMonth::validate(const int year, const int month) {
        if (month == 0 || month > 12 || month < -12) {
            throw std::invalid_argument("illegal rab-byung month: " + std::to_string(month));
        }
        if (year < 1950 || year > 2050) {
            throw std::invalid_argument("rab-byung year " + std::to_string(year) + " must between 1950 and 2050");
        }
        const bool leap = month < 0;
        const int m = std::abs(month);
        if (year == 1950 && m < 12) {
            throw std::invalid_argument("month " + std::to_string(month) + " must be 12 in rab-byung year " + std::to_string(year));
        }
        if (leap && m != RabByungYear::from_year(year).get_leap_month()) {
            throw std::invalid_argument("illegal leap month " + std::to_string(m) + " in rab-byung year " + std::to_string(year));
        }
    }

    RabByungMonth RabByungMonth::from_ym(const int year, const int month) {
        return RabByungMonth(year, month);
    }

    RabByungYear RabByungMonth::get_rab_byung_year() const {
        return RabByungYear::from_year(year);
    }

    int RabByungMonth::get_month_with_leap() const {
        return leap ? -month : month;
    }

    int RabByungMonth::get_index_in_year() const {
        int index = month - 1;
        if (leap) {
            index += 1;
        } else {
            if (const int leap_month = get_rab_byung_year().get_leap_month(); leap_month > 0 && month > leap_month) {
                index += 1;
            }
        }
        return index;
    }

    bool RabByungMonth::is_leap() const {
        return leap;
    }

    std::string RabByungMonth::get_name() const {
        return std::string(leap ? "闰" : "") + std::string(LunarMonth::NAMES[month - 1]);
    }

    std::string RabByungMonth::get_alias() const {
        return (leap ? "闰" : "") + ALIAS[month - 1];
    }

    std::string RabByungMonth::to_string() const {
        return get_rab_byung_year().to_string() + get_name();
    }

    RabByungMonth RabByungMonth::next(const int n) const {
        if (n == 0) {
            return from_ym(get_year(), get_month_with_leap());
        }
        int m = get_index_in_year() + 1 + n;
        RabByungYear y = get_rab_byung_year();
        if (n > 0) {
            int month_count = y.get_month_count();
            while (m > month_count) {
                m -= month_count;
                y = y.next(1);
                month_count = y.get_month_count();
            }
        } else {
            while (m <= 0) {
                y = y.next(-1);
                m += y.get_month_count();
            }
        }
        bool is_leap = false;
        if (const int leap_month = y.get_leap_month(); leap_month > 0) {
            if (m == leap_month + 1) {
                is_leap = true;
            }
            if (m > leap_month) {
                m--;
            }
        }
        return from_ym(y.get_year(), is_leap ? -m : m);
    }

    int RabByungMonth::get_day_count() const {
        return 30 + static_cast<int>(get_leap_days().size()) - static_cast<int>(get_miss_days().size());
    }

    std::vector<int> RabByungMonth::get_special_days() const {
        if (const auto it = DAYS.find(get_year() * 13 + get_index_in_year()); it != DAYS.end()) {
            return it->second;
        }
        return {};
    }

    std::vector<int> RabByungMonth::get_leap_days() const {
        auto l = std::vector<int>();
        const auto days = get_special_days();
        for (const int d : days) {
            if (d > 0) {
                l.push_back(d);
            }
        }
        return l;
    }

    std::vector<int> RabByungMonth::get_miss_days() const {
        auto l = std::vector<int>();
        const auto days = get_special_days();
        for (const int d : days) {
            if (d < 0) {
                l.push_back(-d);
            }
        }
        return l;
    }

    bool RabByungMonth::equals(const RabByungMonth &other) const {
        return to_string() == other.to_string();
    }

    RabByungDay RabByungMonth::get_first_day() const {
        return RabByungDay(get_year(), get_month_with_leap(), 1);
    }

    std::vector<RabByungDay> RabByungMonth::get_days() const {
        auto l = std::vector<RabByungDay>();
        auto miss_days = get_miss_days();
        auto leap_days = get_leap_days();
        const int y = get_year();
        const int m = get_month_with_leap();
        for (int i = 1; i < 31; i++) {
            if (std::find(miss_days.begin(), miss_days.end(), i) != miss_days.end()) {
                continue;
            }
            l.emplace_back(y, m, i);
            if (std::find(leap_days.begin(), leap_days.end(), i) != leap_days.end()) {
                l.emplace_back(y, m, -i);
            }
        }
        return l;
    }

    const std::array<std::string_view, 30> RabByungDay::NAMES = {
        "初一", "初二", "初三", "初四", "初五", "初六", "初七", "初八", "初九", "初十", "十一", "十二", "十三", "十四", "十五", "十六", "十七", "十八", "十九", "二十", "廿一", "廿二", "廿三", "廿四", "廿五", "廿六", "廿七", "廿八", "廿九", "三十"
    };

    void RabByungDay::validate(const int year, const int month, const int day) {
        if (day == 0 || day < -30 || day > 30) {
            throw std::invalid_argument("illegal day " + std::to_string(day) + " in " + std::to_string(month));
        }
        const RabByungMonth m = RabByungMonth::from_ym(year, month);
        const bool leap = day < 0;
        const int d = std::abs(day);
        if (leap) {
            if (std::vector<int> l = m.get_leap_days(); std::find(l.begin(), l.end(), d) == l.end()) {
                throw std::invalid_argument("illegal leap day " + std::to_string(d) + " in " + m.to_string());
            }
        }
        if (!leap) {
            if (std::vector<int> l = m.get_miss_days(); std::find(l.begin(), l.end(), d) != l.end()) {
                throw std::invalid_argument("illegal day " + std::to_string(d) + " in " + m.to_string());
            }
        }
    }

    RabByungDay RabByungDay::from_ymd(const int year, const int month, const int day) {
        return RabByungDay(year, month, day);
    }

    RabByungDay RabByungDay::from_solar_day(const SolarDay& solar_day) {
        int days = solar_day.subtract(SolarDay::from_ymd(1951, 1, 8));
        RabByungMonth m = RabByungMonth::from_ym(1950, 12);
        int count = m.get_day_count();
        while (days >= count) {
            days -= count;
            m = m.next(1);
            count = m.get_day_count();
        }
        int day = days + 1;
        for (const int d : m.get_special_days()) {
            if (d < 0) {
                if (day >= -d) {
                    day++;
                }
            } else if (d > 0) {
                if (day == d + 1) {
                    day = -d;
                    break;
                }
                if (day > d + 1) {
                    day--;
                }
            }
        }
        return RabByungDay(m.get_year(), m.get_month_with_leap(), day);
    }

    RabByungMonth RabByungDay::get_rab_byung_month() const {
        return RabByungMonth::from_ym(year, month);
    }

    bool RabByungDay::is_leap() const {
        return leap;
    }

    int RabByungDay::get_day_with_leap() const {
        return leap ? -day : day;
    }

    std::string RabByungDay::get_name() const {
        return std::string(leap ? "闰" : "") + std::string(NAMES[day - 1]);
    }

    std::string RabByungDay::to_string() const {
        return get_rab_byung_month().to_string() + get_name();
    }

    int RabByungDay::subtract(const RabByungDay& target) const {
        return get_solar_day().subtract(target.get_solar_day());
    }

    SolarDay RabByungDay::get_solar_day() const {
        RabByungMonth m = RabByungMonth::from_ym(1950, 12);
        const RabByungMonth cm = get_rab_byung_month();
        int n = 0;
        while (!m.equals(cm)) {
            n += m.get_day_count();
            m = m.next(1);
        }
        int t = day;
        for (const int d : m.get_special_days()) {
            if (d < 0) {
                if (t > -d) {
                    t--;
                }
            } else if (d > 0) {
                if (t > d) {
                    t++;
                }
            }
        }
        if (leap) {
            t++;
        }
        return SolarDay::from_ymd(1951, 1, 7).next(n + t);
    }

    RabByungDay RabByungDay::next(const int n) const {
        return get_solar_day().next(n).get_rab_byung_day();
    }

    int Event::get_char_index(const int index) const {
        return static_cast<int>(EventManager::CHARS.find(data[index]));
    }

    int Event::get_value(const int index) const {
        return get_char_index(index) - 31;
    }

    std::array<int, 2> Event::get_month(const int year) const {
        int y = year;
        int m = get_value(2);
        if (m > 12) {
            m = 1;
            y += 1;
        }
        return {y, m};
    }

    void Event::validate(const std::string &data) {
        if (data.empty()) {
            throw std::invalid_argument("illegal event data: empty");
        }
        if (data.length() != 9) {
            throw std::invalid_argument("illegal event data: " + data);
        }
    }

    EventBuilder Event::builder() {
        return {};
    }

    namespace {

    bool is_event_data(const std::string_view data) {
        if (data.size() != 9 || data[0] != '@') return false;
        for (std::size_t i = 1; i < data.size(); ++i) {
            const unsigned char c = static_cast<unsigned char>(data[i]);
            if (!std::isalnum(c) && c != '_') return false;
        }
        return true;
    }

    std::optional<std::size_t> find_event_record(const std::string_view name) {
        const std::string_view data = EventManager::DATA;
        for (std::size_t pos = 0; (pos = data.find('@', pos)) != std::string_view::npos; ++pos) {
            if (pos + 9 > data.size() || !is_event_data(data.substr(pos, 9))) continue;
            if (data.substr(pos + 9, name.size()) == name) return pos;
        }
        return std::nullopt;
    }

    }  // namespace

    std::optional<Event> Event::from_name(std::string_view name) {
        if (const auto pos = find_event_record(name)) {
            return Event(std::string(name), EventManager::DATA.substr(*pos, 9));
        }
        return std::nullopt;
    }

    std::vector<Event> Event::from_solar_day(const SolarDay &d) {
        std::vector<Event> l;
        for (const auto &e: all()) {
            if (auto t = e.get_solar_day(d.get_year()); t && d.equals(t.value())) {
                l.push_back(e);
            }
        }
        return l;
    }

    std::vector<Event> Event::all() {
        std::vector<Event> l;
        const std::string& data = EventManager::DATA;
        for (std::size_t pos = 0; (pos = data.find('@', pos)) != std::string::npos; ++pos) {
            if (pos + 9 > data.size() || !is_event_data(std::string_view(data).substr(pos, 9))) continue;
            const std::size_t name_start = pos + 9;
            std::size_t end = data.find('@', name_start);
            if (end == std::string::npos) end = data.size();
            if (end > name_start) {
                l.emplace_back(data.substr(name_start, end - name_start), data.substr(pos, 9));
            }
            pos = end == 0 ? 0 : end - 1;
        }
        return l;
    }

    EventType Event::get_type() const {
        switch (get_char_index(1)) {
            case 1:
                return EventType::SOLAR_WEEK;
            case 2:
                return EventType::LUNAR_DAY;
            case 3:
                return EventType::TERM_DAY;
            case 4:
                return EventType::TERM_HS;
            case 5:
                return EventType::TERM_EB;
            default: ;
        }
        return EventType::SOLAR_DAY;
    }

    std::string Event::get_name() const {
        return name;
    }

    std::string Event::get_data() const {
        return data;
    }

    int Event::get_start_year() const {
        int n = 0;
        const int size = static_cast<int>(EventManager::CHARS.length());
        for (int i = 0; i < 3; ++i) {
            n = n * size + get_char_index(6 + i);
        }
        return n;
    }

    std::optional<SolarDay> Event::get_solar_day(int year) const {
        if (year < get_start_year()) {
            return std::nullopt;
        }
        std::optional<SolarDay> d;
        switch (get_type()) {
            case EventType::SOLAR_DAY:
                d = get_solar_day_by_solar_day(year);
                break;
            case EventType::SOLAR_WEEK:
                d = get_solar_day_by_week(year);
                break;
            case EventType::LUNAR_DAY:
                d = get_solar_day_by_lunar_day(year);
                break;
            case EventType::TERM_DAY:
                d = get_solar_day_by_term(year);
                break;
            case EventType::TERM_HS:
                d = get_solar_day_by_term_heaven_stem(year);
                break;
            case EventType::TERM_EB:
                d = get_solar_day_by_term_earth_branch(year);
                break;
        }
        if (!d) {
            return std::nullopt;
        }
        const int offset = get_value(5);
        return offset == 0 ? d : d->next(offset);
    }

    std::optional<SolarDay> Event::get_solar_day_by_solar_day(const int year) const {
        const std::array<int, 2> month = get_month(year);
        const int y = month[0];
        const int m = month[1];
        const int d = get_value(3);
        const int delay = get_value(4);
        if (const int last_day = SolarMonth::from_ym(y, m).get_day_count(); d > last_day) {
            if (delay == 0) {
                return std::nullopt;
            }
            if (delay < 0) {
                return SolarDay::from_ymd(y, m, d + delay);
            }
            return SolarDay::from_ymd(y, m, last_day).next(delay);
        }
        return SolarDay::from_ymd(y, m, d);
    }

    std::optional<SolarDay> Event::get_solar_day_by_lunar_day(const int year) const {
        const std::array<int, 2> month = get_month(year);
        const int y = month[0];
        const int m = month[1];
        const int d = get_value(3);
        const int delay = get_value(4);
        if (const int last_day = LunarMonth::from_ym(y, m).get_day_count(); d > last_day) {
            if (delay == 0) {
                return std::nullopt;
            }
            if (delay < 0) {
                return LunarDay::from_ymd(y, m, d + delay).get_solar_day();
            }
            return LunarDay::from_ymd(y, m, last_day).get_solar_day().next(delay);
        }
        return LunarDay::from_ymd(y, m, d).get_solar_day();
    }

    std::optional<SolarDay> Event::get_solar_day_by_week(const int year) const {
        // 第几个星期
        const int n = get_value(3);
        if (n == 0) {
            return std::nullopt;
        }
        const SolarMonth m = SolarMonth::from_ym(year, get_value(2));
        // 星期几
        const int w = get_value(4);
        if (n > 0) {
            const SolarDay d = m.get_first_day();
            return d.next(d.get_week().steps_to(w) + 7 * n - 7);
        }
        const SolarDay d = SolarDay::from_ymd(year, m.get_month(), m.get_day_count());
        return d.next(d.get_week().steps_back_to(w) + 7 * n + 7);
    }

    std::optional<SolarDay> Event::get_solar_day_by_term(const int year) const {
        const SolarDay d = SolarTerm::from_index(year, get_value(2)).get_solar_day();
        const int offset = get_value(4);
        return offset == 0 ? d : d.next(offset);
    }

    std::optional<SolarDay> Event::get_solar_day_by_term_heaven_stem(const int year) const {
        const auto d = get_solar_day_by_term(year);
        if (!d) return std::nullopt;
        return d->next(d->get_lunar_day().get_sixty_cycle().get_heaven_stem().steps_to(get_value(3)));
    }

    std::optional<SolarDay> Event::get_solar_day_by_term_earth_branch(const int year) const {
        const auto d = get_solar_day_by_term(year);
        if (!d) return std::nullopt;
        return d->next(d->get_lunar_day().get_sixty_cycle().get_earth_branch().steps_to(get_value(3)));
    }

    EventBuilder EventBuilder::name(const std::string &name) {
        this->_name = name;
        return *this;
    }

    char EventBuilder::get_char(const int index) {
        return EventManager::CHARS[index];
    }

    EventBuilder &EventBuilder::set_value(const int index, const int n) {
        data[index] = EventManager::CHARS[31 + n];
        return *this;
    }

    char EventBuilder::encode_type(const EventType &type) {
        int i = 0;
        switch (type) {
            case EventType::SOLAR_WEEK:
                i = 1;
                break;
            case EventType::LUNAR_DAY:
                i = 2;
                break;
            case EventType::TERM_DAY:
                i = 3;
                break;
            case EventType::TERM_HS:
                i = 4;
                break;
            case EventType::TERM_EB:
                i = 5;
                break;
            default: ;
        }
        return get_char(i);
    }

    EventBuilder &EventBuilder::content(const EventType type, const int a, const int b, const int c) {
        data[1] = encode_type(type);
        return set_value(2, a).set_value(3, b).set_value(4, c);
    }

    EventBuilder EventBuilder::solar_day(const int solar_month, const int solar_day, const int delay_days) {
        return content(EventType::SOLAR_DAY, solar_month, solar_day, delay_days);
    }

    EventBuilder EventBuilder::lunar_day(const int lunar_month, const int lunar_day, const int delay_days) {
        return content(EventType::LUNAR_DAY, lunar_month, lunar_day, delay_days);
    }

    EventBuilder EventBuilder::solar_week(const int solar_month, const int week_index, const int week) {
        return content(EventType::SOLAR_WEEK, solar_month, week_index, week);
    }

    EventBuilder EventBuilder::term_day(const int term_index, const int delay_days) {
        return content(EventType::TERM_DAY, term_index, 0, delay_days);
    }

    EventBuilder EventBuilder::term_heaven_stem(const int term_index, const int heaven_stem_index,
                                                 const int delay_days) {
        return content(EventType::TERM_HS, term_index, heaven_stem_index, delay_days);
    }

    EventBuilder EventBuilder::term_earth_branch(const int term_index, const int earth_branch_index,
                                                  const int delay_days) {
        return content(EventType::TERM_EB, term_index, earth_branch_index, delay_days);
    }

    EventBuilder EventBuilder::start_year(const int year) {
        const int size = static_cast<int>(EventManager::CHARS.length());
        int n = year;
        for (int i = 0; i < 3; ++i) {
            data[8 - i] = get_char(n % size);
            n /= size;
        }
        return *this;
    }

    EventBuilder EventBuilder::offset(const int days) {
        return set_value(5, days);
    }

    Event EventBuilder::build() const {
        return Event(_name, std::string(data.data(), data.size()));
    }

    const std::string EventManager::CHARS = "0123456789ABCDEFGHIJKLMNOPQRSTU_VWXYZabcdefghijklmnopqrstuvwxyz";
    std::string EventManager::DATA;

    void EventManager::remove(const std::string &name) {
        if (const auto pos = find_event_record(name)) {
            DATA.erase(*pos, 9 + name.size());
        }
    }

    void EventManager::save_or_update(const std::string &name, const std::string &data) {
        if (const auto pos = find_event_record(name)) {
            DATA.replace(*pos, 9 + name.size(), data);
        } else {
            DATA += data;
        }
    }

    void EventManager::update(const std::string &name, const Event &event) {
        const std::string data = event.get_data() + (event.get_name().empty() ? name : event.get_name());
        save_or_update(name, data);
    }

    void EventManager::update_data(const std::string &name, const std::string &data) {
        Event::validate(data);
        // 持久化记录 = 9 字符事件数据 + 名称；不能只写 data 否则 from_name 找不到。
        save_or_update(name, data + name);
    }

    void HijriYear::validate(const int year) {
        validate_range(year, -640, 9666, "hijri year");
    }

    HijriYear HijriYear::from_year(const int year) {
        return HijriYear(year);
    }

    int HijriYear::get_day_count() const {
        return is_leap() ? 355 : 354;
    }

    bool HijriYear::is_leap() const {
        const int i = index_of(year - 1, 30);
        return i == 1 || i == 4 || i == 6 || i == 9 || i == 12 || i == 15 || i == 17 || i == 20 || i == 23 || i == 25 || i == 28;
    }

    std::string HijriYear::get_name() const {
        return std::to_string(year) + "年";
    }

    HijriYear HijriYear::next(const int n) const {
        return from_year(year + n);
    }

    std::vector<HijriMonth> HijriYear::get_months() const {
        auto l = std::vector<HijriMonth>();
        for (int i = 1; i < 13; i++) {
            l.push_back(HijriMonth::from_ym(year, i));
        }
        return l;
    }

    HijriMonth HijriYear::get_first_month() const {
        return HijriMonth::from_ym(year, 1);
    }

    const std::array<std::string_view, 12> HijriMonth::NAMES = {
        "穆哈兰姆月", "色法尔月", "赖比尔·敖外鲁月", "赖比尔·阿色尼月", "主马达·敖外鲁月", "主马达·阿色尼月", "赖哲卜月", "舍尔邦月", "赖买丹月", "闪瓦鲁月", "都尔喀尔德月", "都尔黑哲月"
    };

    void HijriMonth::validate(const int year, const int month) {
        validate_range(month, 1, 12, "hijri month");
        HijriYear::validate(year);
    }

    HijriMonth HijriMonth::from_ym(const int year, const int month) {
        return HijriMonth(year, month);
    }

    HijriYear HijriMonth::get_hijri_year() const {
        return HijriYear::from_year(year);
    }

    int HijriMonth::get_day_count() const {
        int d = month % 2 == 0 ? 29 : 30;
        if (month == 12 && get_hijri_year().is_leap()) {
            d++;
        }
        return d;
    }

    int HijriMonth::get_index_in_year() const {
        return month - 1;
    }

    std::string HijriMonth::get_name() const {
        return std::string(NAMES[get_index_in_year()]);
    }

    std::string HijriMonth::to_string() const {
        return get_hijri_year().to_string() + get_name();
    }

    HijriMonth HijriMonth::next(const int n) const {
        const int i = month - 1 + n;
        return from_ym((year * 12 + i) / 12, index_of(i, 12) + 1);
    }

    std::vector<HijriDay> HijriMonth::get_days() const {
        const int size = get_day_count();
        auto l = std::vector<HijriDay>();
        for (int i = 1; i <= size; i++) {
            l.push_back(HijriDay::from_ymd(year, month, i));
        }
        return l;
    }

    HijriDay HijriMonth::get_first_day() const {
        return HijriDay::from_ymd(year, month, 1);
    }

    const std::array<std::string_view, 30> HijriDay::NAMES = {
        "1日", "2日", "3日", "4日", "5日", "6日", "7日", "8日", "9日", "10日", "11日", "12日", "13日", "14日", "15日", "16日", "17日", "18日", "19日", "20日", "21日", "22日", "23日", "24日", "25日", "26日", "27日", "28日", "29日", "30日"
    };

    void HijriDay::validate(const int year, const int month, const int day) {
        if (day < 1 || day > HijriMonth::from_ym(year, month).get_day_count()) {
            throw std::invalid_argument("illegal hijri day: " + std::to_string(year) + "-" + std::to_string(month) + "-" + std::to_string(day));
        }
    }

    HijriDay HijriDay::from_ymd(const int year, const int month, const int day) {
        return HijriDay(year, month, day);
    }

    HijriMonth HijriDay::get_hijri_month() const {
        return HijriMonth::from_ym(year, month);
    }

    std::string HijriDay::get_name() const {
        return std::string(NAMES[day - 1]);
    }

    std::string HijriDay::to_string() const {
        return get_hijri_month().to_string() + get_name();
    }

    JulianDay HijriDay::get_julian_day() const {
        return JulianDay::from_julian_day(floor_div(11 * year + 3, 30) + 354 * year + 30 * month - floor_div(month - 1, 2) + day + 1948055);
    }

    SolarDay HijriDay::get_solar_day() const {
        return SolarDay::from_ymd(622, 7, 16).next(subtract(from_ymd(1, 1, 1)));
    }

    HijriDay HijriDay::next(const int n) const {
        return get_solar_day().next(n).get_hijri_day();
    }

    bool HijriDay::is_before(const HijriDay &other) const {
        return get_compare_index() < other.get_compare_index();
    }

    bool HijriDay::is_after(const HijriDay &other) const {
        return get_compare_index() > other.get_compare_index();
    }

    int HijriDay::get_index_in_year() const {
        return subtract(from_ymd(year, 1, 1));
    }

    int HijriDay::subtract(const HijriDay &other) const {
        return static_cast<int>(get_julian_day().subtract(other.get_julian_day()));
    }

    bool HijriDay::equals(const HijriDay &other) const {
        return to_string() == other.to_string();
    }

    RabByungMonth::RabByungMonth(const int year, const int month): MonthUnit(year, std::abs(month)), leap(month < 0) {
            static std::once_flag flag;
            std::call_once(flag, [] {
                int y = 1950;
                int m = 11;
                std::istringstream years(R"(2c>,182[>1:2TA4ZI=n1E2Bk1J2Ff3Mk503Oc62g=,172^>1:2XA1>2UE2Bo1I2Fj3Lo62Fb3Mf5,03N^72b=1:2]A1>2ZF1B2VI2Em1K2Fe,2Lh1R3Na603P\:172Y>1;2UB2=m2Dq1J2Eh,2Kl1Q3Me603Pa:172^>1;2YA2=p1C2UI,2Dk2Jp3QEc3Mi603Pf:3L[72b?1:2]A1<2UB2XH,2Cn1I2Ei1L2Ie1Q3Na703Q\:2`@1;2XA,4\H;m1B2TI2Em1L2Ij1Q3Nf603Q`903QW:,2[@1;2TB2XI1E4TMAh2Io3RFe3Mj603Pc803Q[;,2^?1;2WA2>q1E2Bm1I2Fi1M2Hc3Of70,3P^82a>1:2[A1>2WE1B2TI2Fm1L2Hf3Ni6,03Oa703PZ:3`A62V>4]F;q1B4YJ>l2Eq1L2Gi3Ml5,03Nd603Q_9172[>1;2XB2>p1E2VK2Fl,1K2Fc3Mh603Pc9172`>1;2\B1>2UD2=j2En,1J2Fg3Mm62Ib3Pj;3M_703R[:2`B1=2YB2=n,1C2TI2Fk1L2Ig1P3Nd703Q_:152X<2[A,2<q1B2WI2Ep1L2Il1Q3Ni703Qc9152[:2^@,1;2WB2>o1E2Bk1I2Fh1M2Ib3Pf803R^9,2a?1;2ZA1>2UE2Bp1I2Fl1M2If3Oi80,3Pa803QY:2^A1>2ZE1B4WJ>j2Fp1M2Hi1N2H`,3Od703Q]:162Y>1;2VB2?o1E4VM@h2Gl1M,2Hd3Ng603Qa9172^>1;2ZB1?2UE2@l2Fo1L,2Gg3Mk62H`3Pf:172c?3QY;2_B1>2YD2?o1E,2TK2Fj1M2Ie1P3Mb703R^;172X=2\C1>,2TD2WJ2Fn1L2Ij1P3Ng703Rb:162[<2_B1=,2VC2>m1E4TMAh2Io3QFe3Nl82Ja3Qf:152_;0,3RU<2ZB1>2TE2Bn1I2Fj1M2Je3Pk:2K^3Ra:,03RY;2]A1>2XE1B2TI2Fo1M2Ii1P2Ka3Qd8,03R]:3bB62W>4]F:q1B2?n1F4VNAh2Il1O2Jd,3Pg803Q`:162\=1;2XB1?2TF2Bl2Ho1N,2Ig3Nk703Qd9162`>1;2]B1?2XE2Ao1G2TM,2Hj1M2Id1P3M_603R\;172W>2\E1@2TE,2?i2Gm1M2Ih1P3Md603Ra;172[=28q1?2WD,2?m2Fq1M2Il1P3Mi72I^3Re:162_<172W=,2ZC2?q1E2Bk1I2Fh1M2Jd1Q3M^52b;16,2Y<2]B1>2VE2Bp1I2Fm1M2Jh1Q2Lb3Re:15,2\;3aC62U>2[E1B4WJ>k1F4TNBg2Jl1P2Le3Qh9,03R`:172Z=1:2VB2?q1F2Bk2Ip1P2Jg,1P2J_3Qc:162^=1;2[B1?2WF2Bo1H2Bg2Ij,1O2Jc3Qg:3L\62c>3QY;3aC72V?2[F1A2TG2Bj,2Hm1N2Jg1P3Mb603R_;182Z>1:2T@2WF2Am,2Gp1M2Ik1P3Mg603Rc;172^>192W?2ZE,2@p1F2Bj2Io3QEe1M2Jb1Q3M]72b=182Z>,2]D1?2VE2Bn1I2Fk1M2Jg1Q3Ma62e<172]=,172U>2YE1B2UI2Fp1N2Jk1Q3Me503M\6,2`<172Y>3_F:2TB2?n1F2Cj2Jo3QDc2Lh1R,3L_52c;172]=1:2XB1?2UF2Cn1I2Eg2Kk1P,2Lb3Rf;162a=1:2]B1?2ZF1B2TH2Dj2Jm,1O2Kf1Q3M`603Q\;182Y?2;q1A2WH2Cm,2Hq1O2Ji1P3Me603Qa;182]>1:2WA2[G2Ap,1G2Bi2Im1P3Mi72I_3Qf;3N\72Eh1:2Z?29o,1@2UF2Bm1I2Fh1M2Je1Q3N`72f?3PY92]>19,2U?2YF2Bq1I2Fm1M2Jj1Q3Nd603O]72`=,182X?4]F:o1B4WI=k1F4UNCi2Jn3REc3Mh503N`6,2c<182\>1:2VA2?q1F2Cm1J2Fg2Lk1R3Mc5,2f<172`=1:2[A1?2XF2Cq1I2Ek2Kn1R,2Lf1R3N_62d>3PZ:3aC72W?2;p1B2WI2Dn1J,2De2Ki1Q3Mc603Q_:182\?1;2VB2<m2Cq1I,2Dh2Jl1P3Mg603Qd;182`?1;2ZA2<p1B,2UH2Cl1I2Ef3Mm82Jc1Q3N_703QY:2]@1;2UA,2XG2Bp1I2Fk1M2Jh1Q3Nc703Q]92`?1:,2X@4\G:n1B2VI2Fp1M2Jl1R3Ng603P`82d>,192[?1;2UA2>o1F2Ck1J2Gg3Mk603Oc70,3OZ82_>1:2YA1?2VF2Cp1J2Fj1M2Gc3Nf5,03O^72b>1:2^B1?4[G;n1C2VJ2Fn1L2Gf,3Mi503Nb603Q]:172Y?1<2UB2>m2Eq1K2Fi,2Kl1R3Mf603Qa:182^?1;2YB2>q1D2VJ,2Dl1J2Fe3Mj603Qg;3N]72c@3QX;2]A1=2VB,2YI2Co1J2Fi1M2Je1Q3Nb703R]:2aA1<2XA,2<n1C2UI2Fn1M2Jj1Q3Nf703Q`903RX:,2[@1<2TB4YJ>l1E4UNBi1J2Ge3Mk703Pc803Q[9,2^?1;2XB2>q1E2Cn1J2Gj1M2Ic3Of70,3P^82b?1;2\A1>2XF1C2UJ2Fm1M2Hf3Ni6,03Oa703Q[:3aB72W>1<2TC2?m2Fq1L2Gi3Ml5,03Ne703Q_:172\>1<2XB2?q1E2WL2Fl,1L2Gd3Ni603Qd:172a?1;2\B1>2VD2>k,2Eo1K2Gh1M2Ic1Q3N`703R\;3aC62U=2YC2>o,1D2TJ2Fl1M2Jh1Q3Ne703R`:162Y<2\B,1=2TC4XJ=j2Fp1M2Jm3QFc3Ni803Qc:152\;2_A,1<2WB2>o1E2Bl1J2Gh1N2Jc3Qg903R^:,2b@1;2[B1>2VE2Cq1J2Gl1N2Jf3Pj80,3Qa803RZ;2_B1>4[F:o1C4XK?k2Fp1M2Ii1O2Ia,3Pd703R^:172Y>1<2VC2?p1F2Ai2Hl1M,2Hd3Oh703Qb:172^>1<2[C1?2UE2Al2Go,1L2Hg3Nl82Ia3Qg;3M]72e@3RZ;3`C72T>2YD2@o1E,2TK2Gk1M2Jf1Q3Nb703R^;172Y=2\D1>,2TD4XK>i2Fo1M2Jj1Q3Ng703Rb;172\<2`C1=,2WC2?n1F4VNBi1J2Gf1N2Kb3Rf:162_;15,2V<2ZB1?2TE2Bn1J2Gk1N2Kf1Q2L^3Rb:,152Z;2^B1>2YE1B2UJ2Go1N2Ji1P2Kb3Qd9,03R];172X>1;2TC2@n1G2Bi2Im1O2Jd,3Ph803Ra:172\>1;2YC1@2UF2Bl2Hp1N,2Ig3Ol82J`3Qe:172a>1;4^C7q1?2XF2Ao1G2UN,2Hj1N2Jd1Q3N`703R];182X>2]F1@2TF,2@j2Gn1M2Jq1Q3Ne703Ra;172\>192T?,2WE2@m1F4TMAf2Im3QEc3Nj82J`3Rf;172_=182W>,2ZD2?q1F2Bl1I2Gj1N2Ke1R3M_62b<17,2Z=2]C1?2WE2Bq1I2Gn1N2Ki1Q3Mb52e;16,2]<172V>4[F:o1B4XK?l1G4UOCh2Jl1Q2Le3Rh:,152`;172Z>1;2WB2@q1G2Cl2Ip1P2K_)");
                std::string ys;
                while (std::getline(years, ys, ',')) {
                    while (!ys.empty()) {
                        const int len = ys[0] - '0';
                        auto data = std::vector<int>();
                        for (int i = 0; i < len; i++) {
                            data.push_back(ys[i + 1] - '5' - 30);
                        }
                        RabByungMonth::DAYS[y * 13 + m] = data;
                        m++;
                        ys = ys.substr(len + 1);
                    }
                    y++;
                    m = 0;
                }
            });
            validate(year, month);
        }

}  // namespace tyme
