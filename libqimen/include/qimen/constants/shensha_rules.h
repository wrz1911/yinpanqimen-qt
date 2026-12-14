// 阴盘奇门遁甲 · libqimen
// 神煞规则表（由 tools/gen-shensha-rules-cpp.py 生成，勿手改）
#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace qimen::shensha {

struct Rule {
    std::string_view name;
    std::vector<int> m;
    std::vector<int> t;
    int x = 0;
    std::map<std::string, std::string> d;
};

const std::vector<Rule>& rules();
const std::vector<std::string_view>& order();

}  // namespace qimen::shensha
