# content 术语表与神煞归属

## 术语内容表

`qimen::content::*()` 返回的是由脚本生成、只读的中文术语表：

- 键：中文显示名，例如“天蓬”“子”“甲”；
- 值：术语/释义；
- 生命周期：进程级静态表；
- 调用方不得修改；
- 不是算法结果 ABI，改动内容不改变盘面计算。

`resolve_shen_sha_key()` 依赖表的**稳定遍历顺序**做“唯一前缀”解析；
因此 `shen_sha_tips()` 等表保持有序 `std::map`，不要改成无序容器。

## 神煞规则表

`tyme::bazi::shensha::Rule`：

```cpp
std::string_view name; // 简称
std::vector<int> m;    // 月/门等参数
std::vector<int> t;    // 时辰/其它参数
int x = 0;             // 适用表编号
std::map<std::string, std::string> d; // 查法参数
```

规则表只读；`d` 的键是规则字段名，不是用户界面文案。
神煞算法在 `tyme::bazi::shensha`，内容表只提供术语说明。

## 修改规则

- 生成文件不要手改，改生成器和源数据；
- 公共 map 的键/顺序如果变化，必须同步测试；
- 算法结果结构与内容查表分离，避免把 UI 文案硬编码进算法。

## 透明查找

`content::ContentMap<T>` 使用 `std::map<std::string, T, std::less<>>`。
排序/遍历语义保持不变，但 `find(std::string_view)` 不再构造临时
`std::string`。神煞规则 `Rule::d` 也使用透明比较器。
