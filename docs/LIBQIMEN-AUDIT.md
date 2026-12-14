# libqimen 最终审核：通用规则回归领域层

> 日期：2026-12-14
> 定位：当前先执行；C++26 审核随后
> 状态：完成（领域计算已回归，UI 导航/绘制保留）
> 目标：UI 只负责绘制与交互；凡是通用规则/领域数据，全部回到 `libqimen`

## 1. 审核原则

- `libqimen`：不依赖 Qt、不依赖 `UiDocument`/`QColor`/`QWidget`，只暴露领域数据与规则；
- UI 层（`app/`）：只做布局、配色、动画、字体、链接导航；
- 判断标准：**换一个前端（CLI/WASM/其他 GUI）是否还需要这段逻辑？**
  - 需要 → 应回 `libqimen`；
  - 只是显示/交互 → 留在 UI。

## 2. 当前候选（需要逐项确认）

| 位置 | 内容 | 现状 | 建议 |
|---|---|---|---|
| `app/mingli_tables.cpp` | 大运/流年/流月/流日/流时选取、年龄、行结构 | **已迁移**：`qimen::analysis::build_mingli_view` | 表格布局/颜色留 UI；领域计算在 libqimen |
| `MainWindow` 的 `ml_dayun_/ml_year_/ml_month_/ml_day_` | 下钻状态与默认年份规则 | UI 成员 | 保留 UI 状态；链接协议属导航，默认值由领域层给出 |
| 大运/流年表选择 | 当前大运/流年、跨年归属 | **已迁移** | `MingLiDayunView` 返回 `visual_yun/selected_year/years` |
| 十神/神煞全称/简称、吉凶分类 | `full_ten_god` 等 | **已迁移**：`names::ten_god_full` | 名称/分类在 libqimen；颜色由 UI 决定 |
| 五行 char→WuXing、四害显示名 | `qimen::wuxing`/`sihai` | 已在 libqimen | 检查 app 是否还有重复映射 |
| 宫位/先后天/长生 | `qimen::names`/`changsheng` | 已在 libqimen | 保持 |
| 金口诀宫格 4×4 排列 | `JinKouView` 的 layout | 纯 UI | 保留 UI；`houses` 数据在 libqimen |
| 盘型导航顺序/图标 | `buildNav` | 纯 UI | 保留 UI；盘型枚举/名称在 libqimen |
| 主题颜色/圆角/动画 | `Theme`/`motion` | 纯 UI | 保留 UI |
| 历史/会话存储 | `HistoryStore`/`SessionController` | app | 不属于领域规则，保持 app |

## 3. 目标设计

```cpp
// libqimen：纯数据，不含 Qt/UiDocument
struct MingLiTableData {
    struct Cell { std::string text; std::string link; int row_span = 1; int col_span = 1; };
    std::vector<std::vector<Cell>> rows;
    std::vector<double> column_ratios;
};

struct MingLiTables {
    MingLiTableData main;
    MingLiTableData da_yun;
    MingLiTableData liu_nian;
    MingLiTableData liu_yue;
    MingLiTableData liu_ri;
    MingLiTableData liu_shi;
    std::vector<std::string> notes;
};
```

- `libqimen` 返回文本/结构/语义 k 线，不返回颜色/字体；
- UI 的 `MingLiView` 把 `MingLiTableData` 映射为 `MingLiCell{UiDocument}`，五行颜色由 UI 根据字符/语义决定；
- 链接字符串（`term:`/`dy:`/`ln:`）属于导航协议，可保留在 UI 或领域层，需明确一边。

## 4. 验收

- `libqimen` 新增数据/规则的单元测试；
- `app/` 不再包含大运/流年/流月/流日/流时选取、十神/神煞分类等通用规则；
- `grep` 检查 app 中重复的领域映射；
- `libqimen` 仍无 Qt、无 UI 类型；
- 现有命理页截图与 ctest 不变。

## 5. 执行顺序

本审核已完成；下一步执行 C++26 纯净性审核。

## 6. 本轮结果（2026-12-14）

- 新增 `libqimen/include/qimen/analysis/mingli_view.h` 与实现：
  - 大运/流年选择、跨年归属、年龄；
  - 流月年份/起点/实际可用月份；
  - 流日/流时计算；
  - 气运说明去 HTML 标签；
  - `current_year` 显式传参，领域层不依赖系统时钟；
- `app/mingli_tables.cpp` 改为消费领域视图，UI 只做表格结构与五行/吉凶配色；
- `names::ten_god_full` 回归 libqimen，术语对话框不再维护名称表；
- 新增 `tools/check_core_no_qt.sh`：libqimen 零 Qt/UI 类型；
- 单测增加 `ten_god_full` 与 `build_mingli_view` 覆盖；
- 保留 UI：链接协议（`dy:/ln:/yue:/ri:`）、下钻状态、表格布局、颜色、字体、动画。

## 7. 审核结论

- "换一个前端是否还需要"的判断：大运/流年/流月/流日/流时选取、年龄/跨年归属、
  气运说明清洗、十神全称解析，已全部在 `libqimen`；
- UI 只负责把领域数据映射成表格/颜色/字体，并处理链接协议与本地下钻状态；
- `libqimen` 仍无 Qt/UI 类型，`tools/check_core_no_qt.sh` 通过；
- 新增单测覆盖 `build_mingli_view` 与 `ten_god_full`，ctest 单测通过。
