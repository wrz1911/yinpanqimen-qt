# L2 文本栈原型报告：HarfBuzz + FreeType vs QTextLayout

> **历史归档**：2026-12-14 的原型报告，结论仍有效，但数据/环境不代表当前基线。
> UI 决策见 [`../decisions/ADR-UI-PURITY.md`](../decisions/ADR-UI-PURITY.md)。

> 日期：2026-12-14
> 状态：POC 完成，结论为"主线保留 QTextLayout"
> 关联：[`../decisions/ADR-UI-PURITY.md`](../decisions/ADR-UI-PURITY.md)

## 1. 目的

验证"自研 C++ 文本栈"（HarfBuzz shaping + FreeType 光栅 + 字形缓存）能否在
中文场景替代 `QTextLayout`，并用数据决定是否迁移 `NativeTextView` / `MingLiView`。

原型：`tools/native_text_probe`（开发期工具，默认不构建）。

## 2. 环境

| 项 | 值 |
|---|---|
| 字体 | Noto Sans CJK SC（`NotoSansCJK-Regular.ttc` index 2） |
| HarfBuzz | 15.2.0 |
| FreeType | 2.15.0 |
| fontconfig | 2.18.4 |
| Qt | 6.12.1（offscreen，QImage 软件绘制） |
| 平台 | Arch Linux x86_64 |

复现：

```bash
cmake -S . -B build -G Ninja -DQIMEN_BUILD_TEXT_PROBE=ON
cmake --build build -j8 --target native_text_probe
QT_QPA_PLATFORM=offscreen ./build/tools/native_text_probe \
    --output .tmp/native-text.png --iterations 100
```

## 3. 方法

- 自研路径：fontconfig 选字体 → FreeType 打开 → HarfBuzz 26.6 定点 shaping →
  逐字形 `FT_Load_Glyph` 光栅 → 字形缓存（glyph id + load flags）→ `QPainter` 合成到 `QImage`；
- 对照路径：同一字体/字号/宽度，`QTextLayout` + `QTextLine` 布局后 `draw`；
- 计时：同一进程内 100 次迭代；分别测冷渲染、热渲染、仅 shaping、
  `QTextLayout` 重建布局、`QTextLayout` 仅绘制（预布局复用，对应 `NativeTextView`）。
- 文本：4 行中文 + 数字 + 符号，共 48 个不同字形。

## 4. 数据（14 px，light hinting）

| 指标 | 值 |
|---|---|
| 冷渲染（含 48 字形光栅） | 4.29 ms |
| 仅 shaping | 0.029 ms/iter |
| 自研热渲染（shape + 缓存查表 + draw） | **0.199 ms/iter** |
| `QTextLayout` 重建布局 + draw | **0.778 ms/iter** |
| `QTextLayout` 仅 draw（复用布局） | **0.338 ms/iter** |
| 字形缓存 | 48 项 / 28 KiB |
| 缓存命中/未命中 | 7325 / 48 |

hinting 对比（14 px）：light 0.196、normal 0.249、none 0.198 ms/iter；肉眼差异很小。

字号对比：

| 字号 | 自研热渲染 | Qt 重建 | Qt 仅 draw | 缓存 |
|---|---|---|---|---|
| 12 px | 0.187 ms | 0.735 ms | — | 48 项 / 20 KiB |
| 14 px | 0.199 ms | 0.778 ms | 0.338 ms | 48 项 / 28 KiB |
| 18 px | 0.238 ms | 0.852 ms | — | 48 项 / 45 KiB |
| 28 px | 0.320 ms | 1.178 ms | 0.731 ms | 48 项 / 102 KiB |

## 5. 质量

- 同字体同字号下，两条路径的字形形状、位置与抗锯齿质量肉眼等价；
- 差异主要在行距：自研按 `face->size->metrics.height`，`QTextLayout` 行高略大；
  属排版参数差异，不是清晰度差异；
- 12/14/18/28 px 均未出现缺字、错位或明显发虚；
- 结论：**质量不是迁移的决定因素**。

## 6. 结论

**主线不迁移到自研文本栈，保留 `QTextLayout`。**

数据依据：

1. `NativeTextView` 已缓存 `QTextLayout`，每帧只 `draw`；自研热渲染相对仅 draw
   的加速约 1.7×（14 px）/ 2.3×（28 px），不足以抵消替换风险；
2. `MingLiView` 每次 `paint` 都重建布局，自研相对重建布局约 3.9×；但表格单元格
   涉及多 run、链接、选中列、跨行与自适应高度，迁移成本高；
3. 自研需自行承担断行、混排、链接命中、DPI 缩放、无障碍文本接口与字体回退，
   而 `QTextLayout` 已覆盖这些能力；
4. 质量无提升，缓存内存也可观（按 3000 常用字估算：14 px 约 1.8 MiB，
   28 px 约 6 MiB）。

## 7. 后续

- 保留原型与数据，作为将来"GPU/RHI 文本渲染"的基础（glyph atlas 可复用
  `FreeType` 位图与缓存键）；
- 若 `MingLiView` 成为性能瓶颈，可先做局部试点（单元格文本短、run 少），
  但必须补齐链接、选中、DPI 与无障碍回归；
- 当前 ADR 的 L3（全 RHI）与 L4（去 Qt 窗口）仍不实施。

## 8. 局限

- 未测 GPU 后端、真实 DPI 缩放与 Wayland 分数缩放；
- 未覆盖 Bidi、emoji、变体选择符与复杂脚本；
- 计时为软件绘制，数据受机器负载影响（同进程相对比较有效）；
- 文本仅一种字体、一组样例。
