# tyme4cpp fork

本目录是 [tyme4cpp](https://github.com/6tail/tyme4cpp) 的内部 fork。

## 上游

| 项 | 值 |
|---|---|
| 原作者 | 6tail |
| 上游版本 | v1.2.1 |
| 上游提交 | `a95c11d21c7f82ae1aa5aef2698bad3080757002` |
| 上游日期 | 2026-11-05 |
| 许可证 | MIT，见 `LICENSE` |

上游 README、CHANGELOG、LICENSE 原样保留；本项目不改变原作者署名与许可。

## fork 目的

让内置历法库与主项目使用同一套最新工具链基线，同时保持公开 API 和算法输出
不变。该 fork 只服务于 libqimen，不向上游提交兼容分支。

## 本地变化

- CMake 目标使用 C++26+，与主项目一致；
- 删除全局 `using namespace std` 与 `using namespace tyme::util`；
- 标准库名称显式限定为 `std::`；
- 头文件使用 `#pragma once`；
- `M_PI` 使用 `std::numbers::pi`；
- 旧 `snprintf` 字符串拼装改为 `std::format`；
- 保留上游的 `int64_t` 跨平台比较索引适配（32 位/Windows 的 `long` 宽度问题）。

**不修改算法、历法规则、公开类型语义或输出格式。**

## 回归基线

演进前保存了 libqimen 时间桥 API 的 8 组日期输出快照，覆盖：

- 1900 起点；
- 普通公历日期；
- 闰年 2 月 29 日与晚子时进位；
- 闰月日期；
- 当前日期；
- 2027 法定假日；
- 2030 年末晚子时；
- 穿壬时间上下文、节气文本、农历简式/全式。

演进前后快照逐行一致；`ctest` 通过。快照保存在本机 data 分区
`/mnt/data/Src/yinpanqimen-dev/tyme-baseline-v1.2.1.txt` 与
`tyme-final.txt`，不提交到项目仓库。

## 上游同步

1. 先下载并对比上游新 tag/commit；
2. 重新应用本 fork 的 C++26 清理和 `int64_t` 适配；
3. 重新生成/对比 API 快照；
4. 通过 `ctest`、`check_core_no_qt.sh` 后更新 `BUNDLED.md`。

上游若发布新版，不能直接用上游文件覆盖本目录。
