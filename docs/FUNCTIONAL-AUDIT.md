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

## 4. 后续提升点

### 已修复的历史 P0

1. `create_chart_data` 对非法日期/时间已返回 `std::expected` 错误，不再返回空盘；
   当前契约见 [`API-REFERENCE.md`](API-REFERENCE.md)。
2. `compute_liu_ri` 在非空 `month_gz` 不匹配时返回明确错误，不再静默返回空列表；
   当前签名与注释见 [`ABI-SURFACE.md`](ABI-SURFACE.md)。

### P1 覆盖空白

3. **`compute_xinpan_fill` 有效锚点路径已纳入自动测试**
   - `test_other_pan_examples` 用 13:00 阳八局锚点验证九宫与外盘干；
   - `qimen_ui_interaction_tests` 通过真实心盘弹窗选择符号并执行“以此宫推算全盘”。

4. **UI 交互回归（已补首批，仍有空白）**
   - `qimen_ui_interaction_tests` 以离屏 QtTest 覆盖：主题循环与面板刷新、山向角度、
     心盘弹窗布盘、金口诀换将口径与点选地分、历史保存/加载、文件对话框的存档
     导出/导入、历史导出/删除/再导入，以及命理表整格链接点击；
   - 剪贴板复制、动画与无障碍/输入法仍未自动验证；命理表链接只覆盖
     `MingLiView` 点击发射 href，主窗口锚点切换尚未做端到端断言；真实桌面原生
     文件对话框仍需人工确认。

5. **独立规则 oracle（已补首批）**
   - 新增 `qimen_rule_oracle_tests`：读取旧 JS 独立实现冻结的
     [`rule_oracle.json`](../tests/data/rule_oracle.json)，对拍时盘、刻盘、山向、
     穿壬、命理（`BaziChart`/`BaZiDaYunResult` 全字段）、八字神煞（含大运/流年槽位）
     与金口诀字段；
   - 金口诀四个旺衰字段已按旧 JS 版口径纳入对拍，fixture 含显式地分用例；
     生成器提交为 [`tools/gen_rule_oracle.cjs`](../tools/gen_rule_oracle.cjs)；
   - 心盘（手工自定义）仍没有同级独立 oracle。

### P2 性能/工程

6. **`compute_bazi` 约 33.4 µs、`compute_mingli` 约 50.8 µs**
   - 这是最近一次记录（见 [`PERFORMANCE-EXPERIMENTS.md`](PERFORMANCE-EXPERIMENTS.md)）；
     更早的 207/238 µs 是优化前基线；
   - 日期核心已表驱动，继续优化（如输出惰性化）会改变 API 形态，需重新测量收益。

7. **线程安全**
   - tyme 热路径使用 `thread_local` 缓存；
   - 已加入多线程确定性回归：6 线程并行调用 `resolve_time` 与六盘型
     `create_chart_data`，每轮与单线程输出指纹比对；可用
     `QIMEN_STRESS_THREADS` / `QIMEN_STRESS_ITERS` 加压；
   - 已补 ThreadSanitizer：`tools/run_sanitizers.sh tsan` 在当前代码上以
     8 线程 × 200 轮运行 `qimen_unit_tests`、`qimen_app_tests`、
     `qimen_rule_oracle_tests`，全部通过。

8. **解析器/序列化 fuzz**
   - `parse_gongli`、`HistoryEntry::fromJson`（随机字段变异与变异 JSON 文本）、
     帮助文本 `help_text::parse` 已加入固定种子的随机/变异性质测试；
   - 新增 `tests/fuzz` libFuzzer 目标：`qimen_fuzz_parse_gongli` 与
     `qimen_fuzz_history_json`（Clang + ASan/UBSan，独立构建开关）；
   - 通过文件对话框导入历史/存档的路径已有 UI 往返测试，但该路径的随机输入
     fuzz 仍未覆盖。

9. **单实例**
   - `qimen_ui_interaction_tests::singleInstanceActivation` 在隔离
     `XDG_RUNTIME_DIR` 下启动真实 sd-varlink 服务并调用 `activateExisting()`，
     验证隐藏窗口被激活；
   - 修复 `SD_VARLINK_SERVER_INHERIT_USERDATA` 缺失导致激活回调拿不到窗口的
     真实缺陷。

### 当前补充验证

`tools/run_sanitizers.sh asan-ubsan --full` 在当前代码上完成完整 ctest，
13/13 通过；`tools/run_sanitizers.sh tsan` 以 8 线程 × 200 轮通过
`qimen_unit_tests`、`qimen_app_tests`、`qimen_rule_oracle_tests`；GCC/Clang
全量 ctest 通过。历史全日期/全功能矩阵的检查数记录仍是上一快照。

## 5. 结论

有效输入域内没有发现新的崩溃或断言失败；当前主要提升点不是“再改算法”，而是：

- 有效路径覆盖；
- 剩余 UI 交互路径；
- 规则语义 oracle；
- 长期 libFuzzer 覆盖与剩余可选 UI 路径。

这些属于下一阶段工程化，不是继续调数字。
