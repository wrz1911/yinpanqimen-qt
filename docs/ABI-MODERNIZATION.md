# qimen 公共 ABI 迁移说明

> 这是 fork，不承诺兼容上游旧 ABI。公共结构以可读性、固定大小和值语义优先。
> 本文明确记录已发生的破坏性变更，方便人类和 LLM 直接引用。

## ChartResult

旧布局使用运行时 map：

```cpp
std::map<int, std::string> ag_m;
std::map<int, std::string> tian_men;
std::map<int, std::string> di_hu;
std::map<int, std::optional<PalaceResult>> pals;
```

新布局使用固定数组：

```cpp
std::array<std::string, 10> hidden_stems;   // 下标 1–9，0 未用
std::array<std::string, 12> tian_men;       // 下标 0–11
std::array<std::string, 12> di_hu;          // 下标 0–11
std::array<std::optional<PalaceResult>, 10> palaces; // 下标 1–9
```

迁移：

| 旧字段 | 新字段 | 说明 |
|---|---|---|
| `ag_m[g]` | `hidden_stems[g]` | g=1..9 |
| `tian_men[i]` | `tian_men[i]` | i=0..11 |
| `di_hu[i]` | `di_hu[i]` | i=0..11 |
| `pals[g]` | `palaces[g]` | 可选值；中宫 5 可能为 nullopt |

推荐使用安全访问器：

```cpp
const qimen::PalaceResult* p = result.palace(3); // 越界返回 nullptr
```

## ShanXiangItem

山向盘也去掉运行时字符串键 map：

| 旧字段 | 新字段 |
|---|---|
| `pals_t["gong3"]` | `palaces[3]` |
| `kong_gongs_t["3"]` | `kong_palaces[3]` |
| `exp[3]` | `expectations[3]` |

下标 1–9；0 未用；中宫 5 不参与山向八宫。

## 文档/注释约定

- 公共头说明下标约定、有效范围、`nullopt` 语义；
- 算法不变量以注释写清，UI 展示格式只在工厂/渲染层处理；
- 任何破坏性 ABI 改动都必须更新本文件；
- 回归顺序固定为：`ctest` → HKO 日期 → Zenodo 干支 → ASan/UBSan 全矩阵 → GCC/Clang。
