# 现代化收尾审计

> 本文件记录本轮目标的最终边界、验证证据和非阻塞后续项。

## 1. 目标完成项

### 公共 ABI / 契约

- `ChartResult` 九宫/天门地户固定数组 + `palace()`；
- `ShanXiangItem` 固定数组；
- `MingLiResult` 四柱数组 + `PillarSlot` + `pillar()/kong_of()`；
- `ChuanRenResult` 删除重复派生 map；
- `PalaceNumber` / `SolarTermIndex` 强类型；
- `content` 查表透明比较器，`string_view` 查找；
- content/神煞查表明确“只读、显示名键、稳定顺序”。

### 错误模型

以下入口使用 `std::expected`：

```text
resolve_time
compute_chart
compute_bazi / compute_dayun / compute_mingli
compute_chuanren
compute_jinkou
compute_liu_ri
create_chart_data
create_jinkou_panel
```

`create_chart_data_from_result` 不引入失败通道，因为它只接受已成功的结果。

### 解析层

tyme 源码实际 `std::regex` 使用为 0：

- 天文级数解码；
- `LegalHoliday` 固定 13 字符记录；
- `EventManager` 固定 9 字符事件记录。

### 三层职责

```text
app       Qt/UI/绘制/显示格式化
  ↓
libqimen  奇门/六盘/命理产品算法
  ↓
tyme      通用历法/干支/节气/五行/八字基础
```

已迁入 `tyme::bazi`：

```text
jie_index_for_month
jie_of_month
jie_days
si_ling_of
wang_xiang_of
liu_yue / liu_ri / liu_shi
```

`libqimen` 只保留产品规则、`Raw*` 适配、`expected` 包装。

### 文档

- [`API-REFERENCE.md`](API-REFERENCE.md)
- [`ABI-MODERNIZATION.md`](ABI-MODERNIZATION.md)
- [`TYME-MODERNIZATION.md`](TYME-MODERNIZATION.md)
- [`LAYER-BOUNDARIES.md`](LAYER-BOUNDARIES.md)
- [`CONTENT-DATA.md`](CONTENT-DATA.md)
- [`FUNCTION-INDEX.md`](FUNCTION-INDEX.md)
- [`BUILD-FAST.md`](BUILD-FAST.md)

公共头有 `@file`；主要函数/字段有 Doxygen；content/神煞表有独立契约。

### 验证门禁

- 全 API golden：`golden_hash = 1261282922915940287`；
- 24 线程快速循环：`QIMEN_JOBS=24 ./tools/fast_cycle.sh`；
- HKO 日期级对拍；
- Zenodo 干支对拍；
- 全日期 ASan/UBSan 扫描；
- GCC/Clang 构建；
- `ctest -j24`。

> 本文件的 ASan/UBSan 全日期扫描与检查数属于收尾阶段历史快照；当前代码验证以
> [`FUNCTIONAL-AUDIT.md`](FUNCTIONAL-AUDIT.md) 和
> [`tyme 回归报告`](https://github.com/wrz1911/tyme4cpp/blob/main/docs/REGRESSION-TEST-REPORT.md)
> 为准。

## 2. 明确保留的设计

### content/神煞 map

保留 `std::map<std::string,T,std::less<>>`：

- 键是中文显示名；
- 只读生成表；
- 唯一前缀解析依赖稳定顺序；
- 有序 map 正是语义的一部分，不改成无序容器。

### qimen 名称表

`names::kHeavenStems/kEarthBranches` 是 tyme 名称的**公共只读投影**。
若直接从 tyme 生成，会让 qimen 公共头反向暴露 tyme；保持投影，由测试保证内容一致。

### 文字五行动色

显示分类已移到 app/theme：

- `app::wuxing_lookup::of` 包含八神、天将、建除等项目固定配色；
- 它只用于文字/符号颜色分类，不参与排盘算法；
- libqimen 只保留 `WuXing` 枚举和四害名称。

### 神煞规则

金口诀课体神煞留在 libqimen；通用八字神煞已迁入 `tyme::bazi::shensha`
（见 [`SHENSHA-BOUNDARIES.md`](SHENSHA-BOUNDARIES.md)）。

## 3. 非阻塞后续项

- 更细的函数级 Doxygen；
- golden 增加更多边界日期；
- 外部 Swiss/DE441 作为独立 oracle 的定期重跑（数据不提交、不链接）；
- `content` 表如需改成编译期 span，可另立目标。

## 4. 验证记录

最终验收命令：

```bash
QIMEN_JOBS=24 ./tools/fast_cycle.sh
python3 tools/verify_astronomy.py
python3 tools/cross_validate_astronomy.py
```

结果：

```text
ctest -j24 全量通过
HKO 0 差异
Zenodo 0 差异
ASan/UBSan 全日期/全功能矩阵 0 失败
GCC 16 / Clang 23 构建通过
```
