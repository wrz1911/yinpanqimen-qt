# Linux zip 发布

默认发布格式是一个 Linux `zip` 包，不制作 Mac/Windows 发布包。
本机执行（不使用 CI）：

```bash
./packaging/zip/make-release-zip.sh
```

输出：

```text
dist/yinpanqimen-qt-<版本>-linux-<架构>.zip
dist/yinpanqimen-qt-<版本>-linux-<架构>.zip.sha256
```

zip 顶层目录为 `yinpanqimen-qt-<版本>-linux-<架构>/`，内含：

- `bin/qimen_app`（Release 构建）
- `share/applications`、`share/metainfo`、`share/mime`、`share/icons`
- `share/licenses`、`share/doc`
- `share/yinpanqimen/varlink`
- `lib/systemd/user/qimen-app.service`、`qimen-app.socket`
- `RELEASE.txt`（运行、依赖和安装说明）

这是面向已安装 Qt6/Wayland/Vulkan 依赖的二进制发布包，不打包 Qt 共享库或
Vulkan 驱动；可直接运行 `./bin/qimen_app`，也可将 `bin share lib` 复制到 `/usr`
使用 systemd 单元。Arch 用户仍可使用 `packaging/arch/PKGBUILD` 生成本地 `.pkg.tar.zst`。

可选环境变量：

- `QIMEN_VERSION`：覆盖版本号（默认读取 `CMakeLists.txt` 的 `VERSION`）
- `QIMEN_JOBS`：构建并行度
- `QIMEN_RUN_TESTS=1`：打包前运行完整 `ctest`
- `QIMEN_ZIP_BUILD_DIR`：Release 构建目录（默认 `build-release`）
- `QIMEN_DIST_DIR`：输出目录（默认 `dist`）

脚本依赖本机同时具备 CMake、Ninja、C++ 编译器、`zip`、`sha256sum` 和 `timeout`，
以及项目正常构建所需的 Qt6/Wayland/Vulkan/systemd 开发包。构建完成后会对包内
二进制执行一次离屏截图 smoke，再生成 zip 与 SHA-256。
