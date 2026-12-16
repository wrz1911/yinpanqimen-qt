# libqimen 整体审核

> 目的：确认 `libqimen` 与新 tyme 的分层、公共 ABI、错误契约、测试和文档达到同一维护标准。
> 详细历史与回归方法见 [`ABI-AUDIT.md`](ABI-AUDIT.md)、[`../libqimen/README.md`](../libqimen/README.md)
> 和 [`tyme 回归报告`](https://github.com/wrz1911/tyme4cpp/blob/main/docs/REGRESSION-TEST-REPORT.md)。

## 1. 公共 ABI 面

`tools/check_abi_docs.py --check` 自动发现并生成：

```text
7 个公共枚举
69 个公共结构
123 个公共函数
```

生成表：

[`ABI-SURFACE.md`](ABI-SURFACE.md)

覆盖范围：

- `types`：`PanType` / `WuXing` / `SiHai` / `CivilTime` / `PalaceNumber` /
  `SolarTermIndex`；
- 结果/模型：`ChartResult`、`ChartData`、`PalaceData`、`ShanXiangItem`、
  `MingLiResult`、`ChuanRenResult`、`JinKouPan`、`XinPanFillResult` 等；
- 请求/选项/分析/content 的公共结构；
- 123 个公共函数签名；
- 所有字段/枚举值的注释。

**内部头已移出公共 ABI**：

```text
libqimen/include/qimen/time/bazi_bridge.h -> libqimen/src/time/bazi_bridge.h
```

`RawBazi*` / `RawLiu*` 是适配实现，不再出现在公共头或 ABI-SURFACE。公共时间桥
只保留 `qimen/time/tyme_bridge.h`。

低层 utility（`utf8`、`format`、名称/内容查询）和 inline constexpr 辅助函数也已
进入函数表；模板反射等无法按普通函数签名解析的接口由头文件说明。

## 2. 错误契约

算法入口统一返回 `std::expected`：

- `resolve_time` / `resolve_chuanren_time`；
- `compute_chart`；
- `compute_bazi` / `compute_dayun` / `compute_mingli`；
- `compute_chuanren` / `compute_jinkou`；
- `create_chart_data` / `create_jinkou_panel`；
- `compute_liu_ri` 的月份不匹配。

纯查询/构造器仍可能在非法索引/非法日期上抛 `std::invalid_argument`；调用方应先做
范围检查或走 `resolve_time`。`XinPanFillResult` 使用结果对象内的 `error` 字段，
不穿透异常。

## 3. 与新 tyme 的分工

- 通用历法/节气/农历/干支/八字基础规则在 `tyme`；
- 通用八字神煞在 `tyme::bazi::shensha`；
- 通用小运规则在 `tyme::bazi::xiaoyun`；
- `libqimen` 只做奇门/命理产品规则、输入转换和 `expected` 错误包装；
- `app` 只做 Qt/UI，不直接 include tyme；
- `libqimen` 公共头不 include tyme；
- 内部实现中直接包含 tyme 头的适配点为 `src/time/tyme_bridge.cpp`、
  `src/time/bazi_bridge.cpp` 与 `src/engine/shensha.cpp`；`src/time/bazi_bridge.h`
  是其中的内部适配头。

保留在 libqimen 的明确边界：

- 奇门九宫/八神/八门/九星/四符值使；
- 四害、空亡、驿马；
- 金口诀、穿壬、山向、命理组合；
- 金口诀课体神煞；
- content 术语释义；
- UI 配色/文字五行显示分类由 app/theme 提供，libqimen 只提供 WuXing 枚举与四害语义。

## 4. 测试与门禁

```text
ctest -j24                全量通过
  qimen_abi_docs          公共 ABI 文档/注释/签名门禁
  qimen_abi_docs_selftest ABI 生成器字段解析自测
  qimen_unit_tests        核心单测 + golden
  qimen_app_tests         APP 服务状态/持久化
  qimen_ui_interaction_tests UI 交互回归（离屏 QtTest）
  qimen_rule_oracle_tests 独立 JS 规则样例对拍（时盘/刻盘/山向/穿壬/命理/神煞/金口诀）
  6 × UI smoke            六盘
  mini/full smoke
HKO 1901–2100             日期级 0 差异
Zenodo                   干支日 0 差异
ASan/UBSan                全日期 + 全功能矩阵
GCC 16 / Clang 23         构建通过
check_core_no_qt          OK
check_pure_cpp            OK
```

> 上面的全日期/全功能 ASan/UBSan 为收尾阶段历史快照；当前验证结果见
> [`FUNCTIONAL-AUDIT.md`](FUNCTIONAL-AUDIT.md)。

## 5. 仍明确保留的取舍

1. `names::kHeavenStems/kEarthBranches` 是 tyme 名称表的公共只读投影；不把 tyme
   暴露到 qimen 公共头；
2. `app::wuxing_lookup::of(char32_t)` 包含八神/天将/建除等显示配色，已移到 app/theme；
   libqimen 只保留 `WuXing` 枚举与四害名称；
3. 内容查表仍使用透明比较器的有序 map，前缀解析依赖稳定顺序；
4. `compute_liu_*` 等产品入口继续保留，内部委托 tyme；
5. 新增 API（bazi_shensha、强类型等）不被包装成上游 ABI 兼容承诺。

## 6. 复核命令

```bash
python3 tools/check_abi_docs.py --check
ctest --test-dir build --output-on-failure -j24
python3 tools/verify_astronomy.py
python3 tools/cross_validate_astronomy.py
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
```

完整实现/性能/上游 tyme 对拍见
[`tyme 回归报告`](https://github.com/wrz1911/tyme4cpp/blob/main/docs/REGRESSION-TEST-REPORT.md)；
本文件只记录 libqimen 自身的 ABI 与维护边界，不重复报告数字。

## 7. 后续静态/边界审计发现

- `parse_gongli` 对超长数字使用 `std::stoi` 会抛 `out_of_range`；已改为
  `std::from_chars`，维持“返回 optional、不抛”的契约；
- `compute_xiaoyun` 迁移到 tyme 后，空/非法干支可能抛出；qimen 适配层捕获并
  返回空列表；
- `compute_dayun_from_chart` 对缺柱/缺大运的公共输入会越界；已加最小结构校验，
  不足时返回空结果；
- `tyme::EventManager::update_data` 原先只写 9 字符数据、不保留名称；已改为
  写入 `data + name`，保证 `Event::from_name` 可查；
- `chuanren.cpp` 删除未使用 `kw_diff`；
- `EventManager::REGEX` 已无使用，删除死接口。

## 8. 暗干第 9 宫修复

人工排盘核对发现 `ChartResult.hidden_stems` 只复制了 1–8 宫，导致 `ChartData` 与
APP 外圈第 9 宫暗干为空；已修正为 1–9 全量复制，并更新 public API golden。
