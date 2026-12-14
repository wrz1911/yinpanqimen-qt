# 独立规则样例 oracle

`rule_oracle.json` 是独立 JS 实现生成后冻结的规则样例，用于对拍当前 C++ `libqimen`。
它只参与测试，不参与构建产物或运行时计算。

## 来源

- 项目：[`wrz1911/daojiayinpan`](https://github.com/wrz1911/daojiayinpan)，MIT；
- 生成时 commit：`3b3113fea4b4b9c7bde08368b957e4916c4ba1e7`；
- 生成日期：2026-12-14；
- 使用文件（SHA-256 记录在 JSON 的 `source.files`）：
  - `qimen_app/js/tyme4j-browser.js`
  - `qimen_app/js/qimen_constants.js`
  - `qimen_app/js/qimen_engine_min.js`
  - `qimen_app/js/qimen_bazi.js`
  - `qimen_app/js/qimen_chuanren.js`
  - `qimen_app/js/yinpan_app.js`

数据由旧 JS 引擎在 Node 的 `vm` 沙箱中直接计算得到；JS 仓库不复制进本项目。
测试 `qimen_rule_oracle_tests` 只读取冻结 JSON，因此不依赖本机存在旧 JS 仓库或网络。
生成器为 [`tools/gen_rule_oracle.cjs`](../../tools/gen_rule_oracle.cjs)：

```bash
DAOJIAYINPAN_ROOT=/path/to/daojiayinpan node tools/gen_rule_oracle.cjs
```

## 覆盖范围

- `qimenShi`：时盘六例，覆盖局数、四柱、旬首、空亡、驿马、值符值使、九宫星门神、
  天地盘干、暗干、四害与 `mp` 标记；六例含伏吟、晚子时、闰日、冬至。
- `qimenKe`：刻盘三例，字段集与时盘相同并额外对拍刻柱 `minute`；含晚子时。
- `shanxiang`：山向三例（0°/123°/359°），各 13 张副盘，对拍角度、山向名、局名、
  旬首/空亡/驿马、值符值使、黄泉、八宫星门神干、空亡标记与渲染辅助值。
- `chuanren`：穿壬四例；覆盖时家/刻家、显式阳贵/阴贵、自选局、用神干支与年命，
  对拍四柱、局名、月将、天盘/天干/天将、贵人位置、建除、三传、刻柱与伏吟。
- `mingli`：命理三例；对拍顶层四柱/空亡/生肖/局名、`BaziChart` 全字段
  （除 `name` 与已在 `shensha` 单独覆盖的神煞列表）以及 `BaZiDaYunResult` 全字段
  （含大运/流年 100 年、起运岁/月/日/年与交运描述）。
- `shensha`：四例八字神煞；四柱四槽以及显式传入的大运/流年干支槽位。
- `jinkou`：六例金口诀；覆盖两种换将口径、默认地分与两例显式地分，比较四柱、
  月将、昼夜、贵人、三传动变、空亡、十二宫干支/将神/贵神/人元/五行/用位、
  当前课与四个旺衰字段。

## 旺衰口径

金口诀旺衰按旧 JS 版：以当前课（默认时支所在地分，或显式 `difen`）的四位五行
确定旺五行，并把当前课四位的旺衰标签复制到十二宫；`wang_wu_xing` 也按当前课。
`ren_wang_shuai` / `gui_wang_shuai` / `jiang_wang_shuai` / `di_fen_wang_shuai`
已全部纳入 oracle 对拍。

## 穿壬字段口径

旧 JS 的 `chuanRenChart` 默认贵人为“阳贵”，当前 C++ 默认按占时昼夜取贵人，这是
AGENTS 明确要求的业务规则；oracle 因此显式传入 `gui_ren`（阳贵/阴贵），默认规则
由 `qimen_unit_tests` 覆盖。以下字段或输入不参与对拍：

- `gui_ren.sun`：旧 JS 表示天将顺逆，当前 C++ 的 `NobleInfo.sun` 表示占时昼夜
  （AGENTS 规定两者不可混用）；`zhi`/`pos` 仍参与；
- `nongli`：C++ 核心保留十二月月名为空的历史行为，准确文本走 `time::lunar_texts`；
- 单字 `yong_shen`：旧 JS 假定至少两个字，当前 C++ 按 AGENTS 支持单天干/单地支；
  oracle 使用完整干支组合。

## 命理字段口径

旧 JS `mingliChart` 内部调用 `baziChart` 时没有传 `name`，也没有给
`computeBaZiDaYun` 传 `minute`，因此 oracle 的 `bz_full.name` 不参与比较，
且 `mingli` 样例统一使用 `minute = 0`，避免把 JS 内部调用遗漏误当成规则差异。
`curYun`/`curFortune` 依赖 `new Date()`，生成器固定当前日期为 2026-12-14，
C++ 用 `now_year = 2026` 对拍。`qiYunDesc` 中的颜色标记在比较前剥离标签，
保留纯文本（与 C++ 公共契约一致）。神煞列表已由 `shensha` 区段单独覆盖，
不在 `mingli` 重复保存。

## 维护

- 修改 `rule_oracle.json` 时必须更新 `source.commit`、生成日期和来源文件哈希；
- 新样例应先在旧 JS 实现上复算，再只把双方定义明确的字段放入 fixture；
- 涉及口径变化时先更新本文件，再改 C++ 或 fixture。
- 重新生成时使用上方命令；JS 仓库不进入本项目，但生成器需要 Node。
