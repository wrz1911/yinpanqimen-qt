# tyme 现代化结构

> `tyme` 是通用历法/干支库，不依赖 qimen/app，也不包含 Qt。
> 目录按领域分类，不再平铺。目录级说明见
> [`../libqimen/third_party/tyme4cpp/tyme/README.md`](../libqimen/third_party/tyme4cpp/tyme/README.md)。

## 当前结构

```text
tyme/
  tyme.h                        聚合头；外部通常只 include 这一行
  core/
    core.h/.cpp                 基础枚举、Culture、单位、LoopTyme
    loop_types.h/.cpp           干支/五行/星宿/神煞等循环类型
    util.h/.cpp                 天文级数、ΔT、解码
    forward.h                   公共前向声明
  calendar/
    calendar.h                  历法聚合头
    solar.h/.cpp                太阳历/节气/儒略日/时间
    lunar.h/.cpp                农历
    extra.h                     太阳历 + 完整农历的辅助类型
    misc.cpp                    月相/物候/民俗辅助实现
    tables.h                    生成的历法表
  bazi/
    bazi.h/.cpp                 童限/大运/小运
    bazi_shensha.h/.cpp         通用八字神煞
  culture/
    optional.h/.cpp             节日/RabByung/Hijri/Event
  internal/
    cache.h/.cpp                线程本地历法缓存
    calendar_helpers.h          表索引与缓存键
```

## include 规则

外部代码：

```cpp
#include "tyme/tyme.h"
```

单模块：

```cpp
#include "tyme/core/core.h"
#include "tyme/calendar/lunar.h"
#include "tyme/bazi/bazi.h"
#include "tyme/bazi/bazi_shensha.h"
#include "tyme/culture/optional.h"
```

`internal/` 不对外公开。

## 已完成的结构改造

- 单体 `tyme.cpp` 拆分为 core/calendar/bazi/culture；
- 名称表从 `vector<string>` 改为 `array<string_view,N>`；
- 名称输入从 `const string&` 改为 `string_view`；
- 节气索引改 `SolarTermIndex` 强类型；
- 通用八字规则（节令/人元司令/王相/流月日时/小运）归入 `tyme::bazi`；
- 通用八字神煞归入 `tyme::bazi::shensha`；
- 懒加载表与缓存移入 `internal/`；
- 解析层不再使用 `std::regex`；
- 公共聚合头缩为模块 include。

## 不在这里的内容

- 奇门九宫/八神/八门/四害：libqimen；
- 金口诀课体神煞：libqimen；
- 中文术语释义：libqimen content；
- Qt/UI：app。

## 验收

```text
ctest -j24 全量通过
HKO 日期级 0 差异
Zenodo 干支 0 差异
ASan/UBSan 全日期/全功能矩阵 0 失败
GCC 16 / Clang 23 构建通过
```

完整回归与上游/Swiss 对拍见
[`REGRESSION-TEST-REPORT.md`](../libqimen/third_party/tyme4cpp/docs/REGRESSION-TEST-REPORT.md)；
历史性能/实验记录见 [`PERFORMANCE-EXPERIMENTS.md`](PERFORMANCE-EXPERIMENTS.md)。

## include 路径迁移

旧扁平路径已删除：

```text
tyme/core.h          -> tyme/core/core.h
tyme/loop_types.h    -> tyme/core/loop_types.h
tyme/solar.h         -> tyme/calendar/solar.h
tyme/lunar.h         -> tyme/calendar/lunar.h
tyme/bazi.h          -> tyme/bazi/bazi.h
tyme/bazi_shensha.h  -> tyme/bazi/bazi_shensha.h
tyme/optional.h      -> tyme/culture/optional.h
```

聚合头保持：

```cpp
#include "tyme/tyme.h"
```

这是有意的破坏性 include 调整，不提供旧路径 shim。
