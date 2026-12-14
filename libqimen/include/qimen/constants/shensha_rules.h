// 阴盘奇门遁甲 · libqimen
// 神煞规则表（由 tools/gen-shensha-rules-cpp.py 生成，勿手改）。
//
// Rule::d 的键是四柱槽位/参数名，值是对应的神煞查法参数；
// 规则表只读，不承载 UI 状态，也不承诺顺序 ABI。
#pragma once

#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace qimen::shensha {

struct Rule {
    /// 神煞简称。
    std::string_view name;
    std::vector<int> m;
    std::vector<int> t;
    int x = 0;
    /// 查法参数，键为规则字段名，值为对应参数。
    std::map<std::string, std::string, std::less<>> d;
};

const std::vector<Rule>& rules();
const std::vector<std::string_view>& order();

}  // namespace qimen::shensha
