// 开发验收辅助：从 stdin 读十进制年份，输出对应 ΔT（秒）。
#include <cstdio>
#include <iostream>

#include "tyme/core/util.h"

int main() {
    double year = 0.0;
    while (std::cin >> year) {
        std::printf("%.9f\n", tyme::util::ShouXingUtil::dt_calc(year));
    }
    return 0;
}
