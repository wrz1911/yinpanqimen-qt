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

## 覆盖范围

- `qimenShi`：时盘六例，覆盖局数、四柱、旬首、空亡、驿马、值符值使、九宫星门神、
  天地盘干、暗干、四害与 `mp` 标记；六例含伏吟、晚子时、闰日、冬至。
- `shensha`：四例八字神煞；四柱四槽以及显式传入的大运/流年干支槽位。
- `jinkou`：四例金口诀；覆盖两种换将口径，比较四柱、月将、昼夜、贵人、
  三传动变、空亡、十二宫干支/将神/贵神/人元/五行/用位与当前课。

## 已知口径差异（暂不纳入 oracle 自动判定）

`jinkou` 的 `ren_wang_shuai` / `gui_wang_shuai` / `jiang_wang_shuai` /
`di_fen_wang_shuai` 未写入 fixture：旧 JS 与当前 C++ 的实现不同。旧 JS 用当前课的
四位统一给各宫贴旺衰标签；C++ 以时支所在课确定旺五行，再按各宫自身五行取标签。
这属于规则口径争议，需先由术数口径裁定，不能由旧版本单方面决定。

## 维护

- 修改 `rule_oracle.json` 时必须更新 `source.commit`、生成日期和来源文件哈希；
- 新样例应先在旧 JS 实现上复算，再只把双方定义明确的字段放入 fixture；
- 涉及口径变化时先更新本文件，再改 C++ 或 fixture。
