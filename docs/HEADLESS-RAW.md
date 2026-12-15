# 无头引擎调试（Raw Engine Debug）

> 无头模式不是离屏功能，也不是 UI 的截图/渲染模式。它不初始化 Qt、不创建
> `QApplication`、不使用 `QT_QPA_PLATFORM=offscreen` 或软件背景，直接调用
> `libqimen` 公共引擎接口并输出原始请求与原始结果。

> **归属：Agent 自维护接口。** 本项目是“许愿式编程”实验项目：用户只用自然语言
> 提出 GUI 需求，不直接写代码；无头模式是 Agent 的观察与排错通道，用于避免
> 在看不到引擎状态时猜测。用户不参与这个模式，默认忽略；它不是用户功能，不
> 提供 GUI 入口，也不要求用户运行或验收。CLI 下的排盘只是附带用途，核心是让
> Agent 获得可信赖的原始调试数据并据此自我排错、自我迭代。修改本接口后由
> Agent 自行完成实现、测试与文档更新；发现逻辑问题直接修复，不等用户报告；
> 破坏性变化必须递增 `schema_version`。
> 本模式的文档说明、功能特性、代码注释、CLI、schema、测试与内部命名均由 Agent
> 自主决定，不需要用户评审或参与。

## 1. 定位

无头模式专供 Agent、脚本和排障收集使用：

- 输出 `qimen::time::resolve_time`、`compute_chart`、`compute_chuanren`、
  `compute_mingli` 等公共引擎调用的**原始结构体**；
- 不调用 `create_chart_data`，不输出 UI 使用的 `ChartData`；
- 不把 `--headless` 与 `--screenshot`、`--theme-dump` 混用；
- 正常启动 GUI 时不会进入无头路径，不产生调试日志、缓存或额外推导；
- 只有显式指定入口才运行。

两个等价入口：

| 入口 | 说明 |
|---|---|
| `qimen_headless` | 独立纯 C++ 可执行文件，只链接 `libqimen`，不链接 Qt |
| `qimen_app --headless` | 主程序便捷入口；在 `try`/创建任何 Qt 对象之前分流到同一实现 |

`qimen_app` 仍是 GUI 可执行文件，因此它自身链接 Qt；无头逻辑和实际执行路径不初始化
Qt。需要完全脱离 Qt 运行环境时使用 `qimen_headless`。

## 2. 用法

```bash
# 开发构建产物
./build/headless/qimen_headless --pan shi --time "2026-12-15 19:00:00"
./build/headless/qimen_headless --pan xin --time "2026-12-15 19:00:00" \
    --xin-anchor-palace 4 --xin-deity 符 --xin-heaven-stem 戊 \
    --xin-earth-stem 己 --xin-star 蓬 --xin-gate 休
./build/headless/qimen_headless --pan shanxiang --shanxiang-degree 123 --shanxiang-year 2026
./build/headless/qimen_headless --pan chuanren --time "2026-12-15 19:00:00" \
    --shi-ke 刻家 --zi-ju 阴3
./build/headless/qimen_headless --pan mingli --birth "1990-05-06 07:08:00" --gender 乾造

# 主程序早期分流；不创建 QApplication
./build/app/qimen_app --headless --pan ke --time "2026-12-15 19:03:00" --compact
```

完整参数以 `qimen_headless --help` 为准：

- `--pan <shi|ke|xin|shanxiang|chuanren|mingli|1..6>`，默认 `shi`；
- `--time "YYYY-MM-DD HH:MM[:SS]"`；`T` 分隔、省略秒均可；
- 时/刻/心：`--custom-ju`、`--custom-yinyang`；心盘另有 `--xin-*` 锚点字段；
- 山向：`--shanxiang-degree`、`--shanxiang-year`；未给年份时取 `--time` 的年份；
- 穿壬：`--shi-ke`、`--zi-ju`、`--yong-shen`、`--gui-ren`、`--nian-ming`；
- 命理：`--birth`（缺省用 `--time`）、`--gender`、`--name`、`--now-year`；
- `--compact` 单行 JSON；`--output <path>` 写文件；`--help`。

选项按盘型严格校验。比如时盘使用 `--gender` 会直接返回用法错误，不会静默忽略。

## 3. 输出

默认输出一份 JSON（`--compact` 为单行）：

```json
{
  "schema": "qimen.headless.engine_raw",
  "schema_version": 1,
  "ok": true,
  "mode": "shi",
  "mode_name": "时盘",
  "inputs": { "...": "归一化后的真实输入" },
  "steps": [
    {
      "step": 1,
      "stage": "resolve_time",
      "function": "qimen::time::resolve_time",
      "request": { "...": "ChartRequest" },
      "result": { "...": "SolarContext 全字段" }
    }
  ],
  "checks": [
    { "name": "chart_result_palace_shape", "ok": true, "detail": "..." }
  ],
  "error": null,
  "provenance": {
    "engine": "libqimen",
    "interface": "public_engine_api",
    "ui_contract": false,
    "data_profile": "engine_raw"
  },
  "index_conventions": { "...": "数组下标约定" }
}
```

关键约定：

- **每个步骤**包含 `stage`、实际 `function`、完整 `request` 和完整 `result`；
- 引擎失败时该步只有 `request` + `error`，顶层 `ok=false`、`error.kind="engine"`；
- 结构自检失败时顶层 `ok=false`、`error.kind="check"`，原始数据仍保留；
- `checks` 只验证原始结果的结构不变量，不重算排盘，不生成替代结果；
- 所有引擎字段逐字段映射公共结构体，不经过 `ChartData` 或任何 UI 字段映射；
- 不输出时间戳，重复运行应生成相同 JSON（`--now-year` 未给时，命理默认当前
  公历年，并把实际值写入 `inputs.now_year`）；
- 顶层 `provenance.ui_contract=false` 明确表示这不是 UI 契约数据。

### 3.1 各盘型步骤

| 盘型 | 顺序 | 原始结果 |
|---|---|---|
| 时盘 / 刻盘 / 心盘 | `resolve_time` → `compute_chart` | `SolarContext`、`ChartResult` |
| 心盘带 `--xin-*` | 追加 `compute_xinpan_fill` | `XinPanFillInput`、`XinPanFillResult` |
| 山向 | `compute_shanxiang` | 13 张 `ShanXiangItem` |
| 穿壬 | `resolve_chuanren_time` → `compute_chuanren` → `compute_chart` | 穿壬上下文、`ChuanRenResult`、基础九宫 `ChartResult` |
| 命理 | `resolve_time` → `compute_chart` → `compute_bazi` → `compute_mingli` | 时间上下文、基础九宫、`BaziChart`、`MingLiResult` |

命理聚合层内部本来会调用基础九宫/八字/大运；无头层把其中可独立复现的
`compute_chart`、`compute_bazi` 单独记录，最终再由 `compute_mingli` 给出聚合
结果。大运结果保存在 `MingLiResult.bz`，原始 `compute_mingli` 返回的
`bz_full` 也完整保留。

### 3.2 数组下标

输出不改写 `libqimen` 的原始数组布局：

- `ChartResult.palaces` / `hidden_stems`：长度 10，`1..9` 对应九宫，`0` 不使用；
  `palaces[5]` 可为 `null`；`tian_men` / `di_hu` 长度 12，按地支 `0..11`；
- `ChuanRenResult.tian_pan` / `tian_gans` / `tian_jiangs`：长度 13，`1..12` 有效；
  `duty_by_branch` 长度 12，按地支 `0..11`；`tgsz` / `dzsz` 长度 5，`1..4` 有效；
- `ShanXiangItem.palaces` / `expectations`：长度 10，`1..9` 有效；一次返回 13 张副盘；
- `XinPanFillResult.cells` / `an_gan`：长度 9，按宫号 `1..9` 顺序存放。

### 3.3 步骤粒度

`steps` 的粒度是 **libqimen 公共引擎调用**。每个调用保留完整请求和完整原始结果
（包括 `ChartResult` 里的局、旬首、空亡、驿马、值符/值使、九宫、暗干、外环等）。
无头层不会在引擎之外重新计算或猜测未公开的局部中间变量；需要更细的引擎内部
trace 时，应在 `libqimen` 中显式增加 trace 接口，而不是由无头层另写一套算法。

## 4. 退出码与错误

| 退出码 | 含义 | 输出 |
|---|---|---|
| 0 | 成功 | JSON，`ok=true` |
| 1 | 引擎/自检失败，或输出文件写入失败 | 引擎/自检失败时仍有 JSON（`ok=false`），错误写 stderr |
| 2 | 命令行用法错误 | stderr 诊断，stdout 为空 |

用法示例：

```bash
# 取基础盘结果
qimen_headless --pan shi --time "2026-12-15 19:00:00" --compact \
  | jq '.steps[] | select(.stage=="compute_chart") | .result'

# 只要九宫，按宫号 1..9 展开
qimen_headless --pan shi --time "2026-12-15 19:00:00" --compact \
  | jq -r '.steps[] | select(.stage=="compute_chart") | .result.palaces
           | to_entries[] | select(.key != "0" and .value != null)
           | "宫\(.key): \(.value)"'
```

## 5. 测试

无头测试不需要显示会话，也不经过 Qt：

```bash
./tools/test_on_demand.sh headless
```

`tests/python/test_headless_cli.py` 在移除 `WAYLAND_DISPLAY`/`DISPLAY`/
`DBUS_SESSION_BUS_ADDRESS` 且设置 `QT_QPA_PLATFORM=invalid` 的环境下，分别验证
`qimen_headless` 与 `qimen_app --headless`：六种盘型、原始字段、心盘填充、
命理子步骤、错误路径、`--output`、严格参数校验，以及独立可执行文件不链接 Qt。

与 UI 验收的边界：

- `--headless`：引擎原始数据，无 Qt、无截图、无渲染；
- `--screenshot` / Qt 离屏：开发期 UI 预览，**不是**无头模式，也不是测试/验收手段；
- 真实桌面 UI 验收仍走 `./tools/test_on_demand.sh desktop`。

## 6. API 行为变更时由 Agent 自同步

用户提出新需求后，只要 `libqimen` 的 API 行为、字段、错误语义或盘型流程发生
变化，Agent 就主动更新本接口，不等待用户提醒，也不询问用户是否更新：

1. 检查 `headless/headless.cpp`：请求构造、调用顺序、盘型分支、校验和退出码；
2. 检查 `headless/raw_json.h` / `raw_json.cpp`：新增/删除/改名字段的完整映射；
3. 更新 `tests/python/test_headless_cli.py`：步骤断言、字段断言、错误路径；
4. 更新本文档的 schema、步骤表、下标约定和示例；
5. 若现有 JSON 结构被破坏，递增 `headless/headless.cpp` 的 `kSchemaVersion`；
6. 自建并运行 `./tools/test_on_demand.sh headless`；公共头/ABI 变化时再跑
   `./tools/test_on_demand.sh abi`；必要时由 Agent 自行运行真实桌面验证；
7. 无头模式始终输出当前引擎的原始真实数据，不能停留在旧字段或旧行为快照。

这是 Agent 的维护责任：用户只关心 GUI 需求与结果，不需要参与上述决定或验收。
