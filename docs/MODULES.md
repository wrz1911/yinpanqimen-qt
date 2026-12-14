# 模块地图

> 给人类和 LLM 的最短入口：先看本文件，再看对应公共头。

## 依赖方向

```text
qimen/time            时间/历法桥，唯一 include tyme 的边界
    ↓
qimen/engine          六盘/八字/命理/穿壬/山向/金口诀/心盘
    ↓
qimen/model           ChartData / ChartResult / PalaceData / 请求结构
    ↓
qimen/constants       名称/神煞/五行/长生/四害等静态表
qimen/content         术语与详细释义（只读生成表）
```

`libqimen` 不依赖 Qt/UI。

## 公共契约

- 错误：算法入口优先返回 `std::expected`；
- 时间：`CivilTime` 是本地北京时间口径，不带时区；
- 宫号：传统 1–9；`ChartData::palaces` 是 UI 存储 0-based，使用 `operator[]`；
- 结果：`ChartResult` 固定数组 + `palace(g)`；`MingLiResult` 四柱数组 + `PillarSlot`；
- 迁移：旧 ABI 不保证兼容，见 [`ABI-MODERNIZATION.md`](ABI-MODERNIZATION.md)。

## 目录

| 目录 | 职责 | 文档 |
|---|---|---|
| `qimen/time` | 民用时间、农历、四柱、节气 | [`API-REFERENCE`](API-REFERENCE.md) |
| `qimen/engine` | 六盘与命理算法 | 公共头注释 |
| `qimen/model` | 结果/界面数据契约 | [`ABI-MODERNIZATION`](ABI-MODERNIZATION.md) |
| `qimen/content` | 术语/释义只读表 | [`CONTENT-DATA`](CONTENT-DATA.md) |
| `qimen/constants` | 静态规则表 | [`CONTENT-DATA`](CONTENT-DATA.md) |
| `tyme` | 内置历法库 fork | [`TYME-MODERNIZATION`](TYME-MODERNIZATION.md) |

## 阅读顺序建议

1. [`API-REFERENCE.md`](API-REFERENCE.md)
2. [`ABI-MODERNIZATION.md`](ABI-MODERNIZATION.md)
3. 对应模块公共头
4. 本文件
