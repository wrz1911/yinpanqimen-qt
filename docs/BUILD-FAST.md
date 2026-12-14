# 快速构建与测试

本机 24 核，项目使用 Ninja；推荐把编译和测试都跑满线程：

```bash
QIMEN_JOBS=24 ./tools/fast_cycle.sh
```

脚本默认使用独立 `build-fast/`，不污染现有 `build/`。

## 脚本做了什么

- Ninja 生成器；
- `RelWithDebInfo`；
- 24 线程编译；
- `ctest -j24` 并行测试；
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
ctest -j24：1.50–1.55 s
增量无改动：0.05 s
```

## 注意

- `ccache`/`mold` 不存在时脚本自动跳过，不改变项目默认 CMake；
- 默认 `build/` 不动，避免破坏已有 IDE/调试配置；
- UI smoke 测试也可以并行执行，但若某个桌面会话不稳定，改用 `ctest -j1`；
- 并行数不要超过物理核数太多，链接阶段受内存/IO 影响更大。
