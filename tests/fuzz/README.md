# libFuzzer 目标

本目录是 Clang/libFuzzer 开发构建，不参与默认 CMake 配置和 ctest。
只使用独立构建目录，避免给普通构建引入 sanitizer/覆盖插桩。

```bash
cmake -S . -B build-fuzz -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DQIMEN_BUILD_APP=OFF -DQIMEN_BUILD_TESTS=OFF -DQIMEN_BUILD_FUZZERS=ON
cmake --build build-fuzz --target \
  qimen_fuzz_parse_gongli qimen_fuzz_history_json -j
cp -r tests/fuzz/corpus /tmp/qimen-fuzz-corpus
./build-fuzz/tests/fuzz/qimen_fuzz_parse_gongli \
  -max_total_time=60 /tmp/qimen-fuzz-corpus/parse_gongli
./build-fuzz/tests/fuzz/qimen_fuzz_history_json \
  -max_total_time=60 /tmp/qimen-fuzz-corpus/history_json
```

- 运行前复制 corpus，避免 libFuzzer 把新发现输入写回仓库；
- `QIMEN_BUILD_FUZZERS` 要求 Clang，并要求关闭普通 APP/TESTS 目标；
- 当前 harness：`parse_gongli` 和 `HistoryEntry::fromJson`；
- 帮助文本解析仍由 `qimen_ui_interaction_tests` 的固定种子性质测试覆盖。
