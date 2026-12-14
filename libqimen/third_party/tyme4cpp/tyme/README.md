# tyme 目录

`tyme` 是项目内置的通用历法/干支库。目录按领域分类，不再平铺。

```text
tyme/
  tyme.h                聚合头；外部通常只 include 这一行
  core/
    core.h/.cpp          基础枚举、单位、LoopTyme
    loop_types.h/.cpp    干支/五行/星宿/神煞等循环类型
    util.h/.cpp          天文级数、ΔT、解码
    forward.h            公共前向声明
  calendar/
    calendar.h           历法聚合头
    solar.h/.cpp         太阳历/节气/儒略日/时间
    lunar.h/.cpp         农历
    extra.h              同时依赖太阳历与农历的辅助类型
    misc.cpp             月相/物候/民俗辅助实现
    tables.h             生成的历法表
  bazi/
    bazi.h/.cpp          童限/大运/小运
    bazi_shensha.h/.cpp  通用八字神煞
  culture/
    optional.h/.cpp      节日/RabByung/Hijri/Event
  internal/
    cache.h/.cpp         线程本地历法缓存
    calendar_helpers.h   表索引与缓存键
```

## include 规则

外部代码：

```cpp
#include "tyme/tyme.h"
```

需要单模块时：

```cpp
#include "tyme/core/core.h"
#include "tyme/calendar/lunar.h"
#include "tyme/bazi/bazi.h"
#include "tyme/bazi/bazi_shensha.h"
#include "tyme/culture/optional.h"
```

`internal/` 不对外公开。

## 边界

- tyme 不依赖 `qimen` 或 `app`；
- tyme 不包含 Qt；
- 通用八字神煞在 `tyme::bazi::shensha`；
- 金口诀课体神煞属于 libqimen，不在 tyme。

## 相关文档

- [`docs/TYME-MODERNIZATION.md`](../../../../docs/TYME-MODERNIZATION.md)
- [`docs/REGRESSION-TEST-REPORT.md`](../docs/REGRESSION-TEST-REPORT.md)
- [`docs/LAYER-BOUNDARIES.md`](../../../../docs/LAYER-BOUNDARIES.md)
