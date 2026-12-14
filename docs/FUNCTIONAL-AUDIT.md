# 全功能验证审计

> 目标：用公开 API 矩阵找真实崩溃、越界、静默失败和覆盖空白；不把“能跑”当成“算法正确”。

## 1. 扫描范围

### 日期与时间

- 1900–2100 全日期，每日 12:00；
- 边界年份：1900/1901/1950/2000/2023/2033/2050/2100；
- 闰年 2 月 29 日、月初/月末；
- 小时 0/1/11/23，分钟 0/59；
- 晚子时进位；
- 表内与表外日期（额外 1800–2200 ASan 扫描）。

### 功能入口

- `resolve_time`、`lunar_texts`；
- `create_chart_data` 六种盘型；
- `create_jinkou_panel`；
- `compute_chart`；
- `compute_shanxiang` 0–359°；
- `compute_bazi`、`compute_dayun`、`compute_xiaoyun`、`compute_yun_shensha`；
- `compute_mingli`；
- `compute_chuanren`；
- `compute_jinkou`、遁法、六亲课、隐课法、报数起法；
- `compute_liu_yue`、`compute_liu_ri`、`compute_liu_shi`；
- `parse_gongli`；
- `compute_xinpan_fill`、`xinpan_build_fly_order`；
- `create_chart_data_from_result`。

### 检查项

- 不抛异常、不崩溃；
- 盘型/柱数/九宫数组；
- 局数 1–9；
- 农历日 1–30、月 1–12；
- 节气索引 0–23；
- 山向 8 宫（中宫不参与）；
- 金口诀 12 宫；
- 命理大运 10 步；
- 输出文本非空、柱文本长度合法；
- ASan/UBSan 全量。

## 2. 结果

```text
日期扫描：1900–2100 全日期
功能矩阵：六盘型 × 边界时刻 × 参数
检查次数：1,760,131
失败：0
ASan/UBSan：0 错误
```

额外 1800–2200 全日期农历不变量扫描：

```text
1,688,522 次检查
失败：0
```

## 3. 本轮发现并已修复

- `LunarYear::get_months()` 从 0 月开始，正常年份必抛异常；
- `LunarMonth::validate()` 字符串字面量越界下标。

见提交：

```text
61805a9 fix(tyme): 修复农历年月份列表与异常构造
```

## 4. 剩余提升点

### P0 行为契约

1. **`create_chart_data` 非法日期返回空盘而不是错误**
   - 例如 2026-13-01、1900-02-29；
   - 当前 `pillars` 为空、无错误字段；
   - UI 可能显示空白而不提示。
   - 建议：新增 `ChartData::error` 或工厂返回 `expected`，但属于 API 变更。

2. **`compute_liu_ri` 月份干支不匹配时静默返回空**
   - 返回 `expected` 成功，但列表为空；
   - 建议：非空 `month_gz` 且无匹配时返回明确错误，或在文档中说明“过滤为空是合法结果”。

### P1 覆盖空白

3. **`compute_xinpan_fill` 有效锚点路径已纳入自动测试**
   - `test_other_pan_examples` 用 13:00 阳八局锚点验证九宫与外盘干；
   - 仍无 UI 交互回归。

4. **UI 只做 smoke，不做交互回归**
   - 保存/加载、复制、主题切换、心盘拖拽、山向角度滑杆、金口诀报数输入都未自动验证。

5. **规则语义没有独立 oracle**
   - 神煞、金口诀、奇门布局目前只有不变量和结构测试；
   - 没有紫金山级别的“数学真值”，只能做文献样例和版本快照。

### P2 性能/工程

6. **`compute_bazi` 约 207 µs、`compute_mingli` 约 238 µs**
   - 日期核心已表驱动，剩余主要是对象/字符串构造；
   - 可继续做输出惰性化，但会改变 API 形态，需单独评估。

7. **线程安全**
   - tyme 热路径使用 `thread_local` 缓存；
   - 已保证单线程确定性，但没有并发压测。

8. **解析器/序列化 fuzz**
   - `parse_gongli`、存档/JSON、帮助文本解析尚未 fuzz。

## 5. 结论

有效输入域内没有发现新的崩溃或断言失败；当前主要提升点不是“再改算法”，而是：

- 错误契约；
- 有效路径覆盖；
- UI 交互回归；
- 规则语义 oracle；
- 并发与 fuzz。

这些属于下一阶段工程化，不是继续调数字。
