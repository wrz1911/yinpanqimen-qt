# MinGW-w64 交叉编译工具链（Linux -> Windows x86_64）
#
# 用法：
#   cmake -S . -B build-win -G Ninja \
#         -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-toolchain.cmake \
#         -DCMAKE_BUILD_TYPE=Debug -DQIMEN_BUILD_APP=OFF -DQIMEN_BUILD_TESTS=ON
#
# 注意：
# - 交叉版可执行文件依赖 MinGW 运行库（libgcc_s_seh-1.dll / libstdc++-6.dll /
#   libwinpthread-1.dll），运行前需放在 exe 同目录或加入 WINEPATH。
# - Qt GUI 交叉编译时，另需目标平台的 Qt（AUR mingw-w64-qt6-base 等）与
#   主机 moc/uic/rcc（QT_HOST_PATH 指向 Linux 的 Qt6）。

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)
set(CMAKE_CROSSCOMPILING_EMULATOR wine)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
