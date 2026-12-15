# 快速构建（测试按需）

本机 24 核，项目使用 Ninja；推荐把编译跑满线程：

```bash
QIMEN_JOBS=24 ./tools/fast_cycle.sh
```

脚本默认使用独立 `build-fast/`，不污染现有 `build/`。

## 脚本做了什么

- Ninja 生成器；
- `RelWithDebInfo`；
- 24 线程编译；
- **不运行测试**；测试按需执行 `./tools/test_on_demand.sh <abi|core|app|desktop>`；
- 可选 `ccache` 作为编译器 launcher；
- 可选 `mold` 作为链接器。

首次或需要重新生成构建目录时：

```bash
QIMEN_JOBS=24 ./tools/fast_cycle.sh --configure
```

## 本机实测

```text
配置：3.22 s
首次完整构建：22.74 s（ccache 冷/部分命中）
ccache 热重建：1.25 s
增量无改动：0.05 s
```

（以上构建耗时是加入按需测试前的历史快照；`ctest` 不再随该脚本运行。）

## 注意

- `ccache`/`mold` 不存在时脚本自动跳过，不改变项目默认 CMake；
- 默认 `build/` 不动，避免破坏已有 IDE/调试配置；
- 测试不再附带执行：只改算法时按需跑 `core`，只有公共 ABI 变化才跑 `abi`；
  UI 改动在真实 KDE Wayland 会话按需跑 `desktop`（窗口会短暂出现在桌面上）；
- 并行数不要超过物理核数太多，链接阶段受内存/IO 影响更大。
