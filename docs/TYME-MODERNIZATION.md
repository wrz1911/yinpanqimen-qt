# tyme 现代化结构

> 目标：把 vendored tyme 从单体历法库改造成边界清晰、可测试、可演进的 C++26 模块库；
> 任何阶段都不改变历法结果，验收以 HKO/Zenodo/Swiss 对拍为准。

## 当前结构

```text
tyme/
  core.h / core.cpp             基础枚举、Culture、单位、LoopTyme
  loop_types.h / loop_types.cpp 干支/五行/星宿/神煞/民俗循环类型
  calendar.h                    历法兼容聚合头（5 行）
  solar.h                       儒略日、太阳历、节气、SolarTime
  lunar.h                       农历年/月/日/时
  calendar_extra.h              同时依赖太阳历与完整农历的辅助类型
  forward.h                     全模块前向声明
  bazi.h / bazi.cpp             童限、大运、小运
  optional.h / optional.cpp     节日、RabByung、Hijri、Event
  tyme.h                        9 行兼容 umbrella
  calendar_misc.cpp             节气/月亮相位/民俗辅助历法
  lunar.cpp                     农历年/月/日/时
  solar.cpp                     太阳历/节气/儒略日/八字基础
  internal/cache.h/.cpp         显式线程本地历法缓存
  internal/calendar_helpers.h   表索引与缓存键
  util.h / util.cpp             天文级数与 ΔT
  calendar_tables.h             生成的历法表
```

## 已完成

### 1. `LoopTyme` 名称表改为只读视图

旧结构：

```cpp
std::vector<std::string> names; // 每个对象复制整张名称表
```

新结构：

```cpp
std::span<const std::string> names; // 指向静态 NAMES
std::string_view get_name_view() const;
```

收益：

```text
compute_chart      19.1 → 13.6 µs
create_chart_data  15.1 →  9.0 µs
compute_chuanren   28.0 → 15.8 µs
compute_bazi      207.0 → 33.4 µs
compute_mingli    238.0 → 57.6 µs
```

原因：干支/节气/循环类型是热路径对象，过去每次构造都复制名称向量；
现在对象只保存索引和指向静态表的 span。

### 2. 名称表改为 string_view

所有 `NAMES` 从 `std::vector<std::string>` 改为
`std::array<std::string_view, N>`；`LoopTyme` 的 span 元素类型同步改为
`std::string_view`，对象不再拥有任何名称字符串。

### 3. 抽出 core 模块

`core.h/core.cpp` 只包含：

- `Culture`
- `AbstractCulture`
- `YearUnit`、`MonthUnit`、`DayUnit`、`WeekUnit`、`SecondUnit`
- `LoopTyme`

不依赖历法算法、缓存或 UI。`tyme.h` 只作为兼容聚合头。

### 3. 公共头降依赖

- 移除公共头中的 `<regex>`；
- `get_name_view()` 提供 `std::string_view`；
- `Element` 自定义名称构造改用 `std::span`，明确生命周期要求。

### 4. 公共头与源码全面分层

- `loop_types.h/.cpp` 承载循环/干支/民俗类型；
- `calendar.h` 承载历法核心声明；
- `bazi.h/.cpp` 承载童限/大运/小运；
- `optional.h/.cpp` 承载节日/RabByung/Hijri/Event；
- `tyme.h` 从 5,647 行缩到 9 行兼容 umbrella；
- `calendar.h` 进一步拆为 `solar.h` / `lunar.h` / `calendar_extra.h`；
- `forward.h` 集中前向声明，避免模块头互相包含；
- 历法缓存移到 `internal/cache.h/.cpp`，不再藏在 `tyme.cpp` 匿名命名空间；
- `LunarYear` 依赖历法表，保留在历法单元。

当前规模：

```text
calendar.h       5 行
tyme.h           9 行
forward.h       ~40 行
core.h         420 行
bazi.h         423 行
optional.h     993 行
lunar.h        ~700 行
loop_types.h  1,631 行
```

## 下一阶段

### Phase 2：历法模块

```text
calendar/
  solar.h/.cpp
  lunar.h/.cpp
  solar_term.h/.cpp
  julian_day.h/.cpp
```

把 `SolarDay/LunarDay/SolarTerm/JulianDay` 从聚合头拆出，保持 `tyme.h` 兼容 include。

### Phase 3：八字模块

```text
bazi/
  eight_char.h/.cpp
  child_limit.h/.cpp
  fortune.h/.cpp
```

### Phase 4：可选模块

```text
optional/
  festivals.h/.cpp
  rab_byung.h/.cpp
  hijri.h/.cpp
  event.h/.cpp
  gods.h/.cpp
```

六盘不用的模块从主头移出，改成独立 target，减少编译与维护面。

### Phase 5：缓存与错误

- `CalendarCache` 显式化，替换四个匿名 `thread_local` map；
- 纯查询不抛异常，构造/解析用 `std::expected`；
- regex 解析移入 `internal/parse`，固定格式用手写 parser。

### Phase 6：强类型

- 干支/节气/循环类型用枚举/索引；
- 名称表 `std::string_view`；
- 字符串只在 UI/导出边界出现。

## 约束

- 每一阶段先跑：
  - `ctest`；
  - HKO 73,049 天/2,474 月首/4,800 节气；
  - Zenodo 干支；
  - Swiss/DE441 节气；
  - ASan/UBSan 全日期；
- 不改变六盘/API 输出语义；
- 不把历法规则当地理/数学真值。

## 公共头依赖清理

- `RabByungMonth` 的内联大构造与 `std::istringstream` 移到 `optional.cpp`；
- 公共头不再包含 `<sstream>`；
- `optional.h` 显式包含 `<stdexcept>`，不依赖传递 include。

## 解析层进展

- `util.cpp` 的 `decode()` 已从 30+ 次 `std::regex_replace` 改为单次字符映射；
- 天文级数解码不再构造 regex，输出与旧实现一致；
- `optional.cpp` / `loop_types.cpp` 的 regex 解析仍待继续迁移。

## 可选模块解析

- `LegalHoliday` 的固定 13 字符假期记录改为直接扫描，不再构造 regex；
- `EventManager` 的持久化事件解析也改为 9 字符事件数据 + 名称的显式扫描；
- 目前 tyme 源码中不再有实际 `std::regex` 使用。
