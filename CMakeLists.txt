cmake_minimum_required(VERSION 3.25)

project(YinPanQiMen
    VERSION 0.1.0
    DESCRIPTION "阴盘奇门遁甲 · Qt Widgets 跨平台排盘"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 64 位硬门槛：不支持 32 位指针/ILP32 目标，也不提供兼容构建。
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "本项目只支持 64 位目标（当前指针宽度 ${CMAKE_SIZEOF_VOID_P} 字节）")
endif()

# 只维护最新 Qt 6.12 基线：全局禁用 6.12 及更早的弃用 API。
add_compile_definitions(QT_DISABLE_DEPRECATED_UP_TO=0x060c00 QT_NO_FOREACH)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Werror=deprecated-declarations>)
endif()

include(cmake/Warnings.cmake)
set(CMAKE_AUTORCC ON)

# MSVC 没有 /std:c++26，C++26 通过 /std:c++latest 启用。
if(MSVC)
    add_compile_options(/std:c++latest)
endif()

include(cmake/Arch.cmake)

# Linux 现代工具链加固；不改变业务逻辑。
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_definitions(_GLIBCXX_ASSERTIONS)
    add_compile_definitions($<$<CONFIG:Release>:_FORTIFY_SOURCE=3>)
    add_compile_options(-fstack-protector-strong -fstack-clash-protection
                        -fno-plt -fzero-call-used-regs=used
                        -ftrivial-auto-var-init=zero)
    add_link_options(-Wl,-z,relro,-z,now)
    if(QIMEN_ARCH_X86_64_V3)
        add_compile_options(-fcf-protection=full)
    endif()
endif()

include(CheckIPOSupported)
check_ipo_supported(RESULT QIMEN_IPO_SUPPORTED OUTPUT QIMEN_IPO_ERROR)
if(QIMEN_IPO_SUPPORTED)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()

option(QIMEN_BUILD_APP   "Build the Qt Widgets application" ON)
option(QIMEN_BUILD_TESTS "Build unit/UI tests"        ON)
option(QIMEN_BUILD_FUZZERS "Build Clang libFuzzer harnesses (requires APP/TESTS off)" OFF)
option(QIMEN_BUILD_TEXT_PROBE "Build the HarfBuzz/FreeType text probe (development)" OFF)
option(QIMEN_BUILD_WAYLAND_VULKAN_PROBE "Build the native Wayland/Vulkan probe (development)" OFF)
option(QIMEN_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
# 文档/许可证安装目录名；保持与当前 Arch 包文件清单一致，打包器可覆盖。
set(QIMEN_INSTALL_PACKAGE_NAME "yinpanqimen-qt-git" CACHE STRING
    "Package name used for share/doc and share/licenses install directories")
# 交叉编译到较新 mingw-w64（CRT 不再导出 __imp___argc）时，Qt6EntryPoint
# 无法链接；打开此项改用控制台入口（Windows 上会附带控制台窗口）。
option(QIMEN_CONSOLE_EXECUTABLE "Build qimen_app as a console executable" OFF)

if(QIMEN_BUILD_FUZZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "QIMEN_BUILD_FUZZERS requires Clang/libFuzzer")
    endif()
    if(QIMEN_BUILD_APP OR QIMEN_BUILD_TESTS)
        message(FATAL_ERROR "QIMEN_BUILD_FUZZERS requires -DQIMEN_BUILD_APP=OFF -DQIMEN_BUILD_TESTS=OFF")
    endif()
endif()

if(QIMEN_WARNINGS_AS_ERRORS)
    if(MSVC)
        add_compile_options(/WX)
    else()
        add_compile_options(-Werror)
    endif()
endif()

add_subdirectory(libqimen)
add_subdirectory(headless)

if(QIMEN_BUILD_APP)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    add_subdirectory(app)
endif()

if(QIMEN_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(QIMEN_BUILD_FUZZERS)
    add_subdirectory(tests/fuzz)
endif()

if(QIMEN_BUILD_TEXT_PROBE OR QIMEN_BUILD_WAYLAND_VULKAN_PROBE)
    add_subdirectory(tools)
endif()

# Linux 桌面集成（desktop / AppStream / MIME / hicolor 图标）。
if(UNIX AND NOT APPLE)
    install(FILES data/linux/com.wrz1911.yinpanqimen.desktop
            DESTINATION share/applications)
    install(FILES data/linux/com.wrz1911.yinpanqimen.metainfo.xml
            DESTINATION share/metainfo)
    install(FILES data/linux/application-x-yinpanqimen.xml
            DESTINATION share/mime/packages)
    install(FILES
            data/linux/icons/hicolor/256x256/apps/com.wrz1911.yinpanqimen.png
            DESTINATION share/icons/hicolor/256x256/apps)
endif()

# 文档与许可证也由 CMake 安装，确保 cmake --install 与包文件清单一致。
install(FILES README.md llms.txt DESTINATION share/doc/${QIMEN_INSTALL_PACKAGE_NAME})
install(DIRECTORY docs/ DESTINATION share/doc/${QIMEN_INSTALL_PACKAGE_NAME}/docs)
install(FILES LICENSE DESTINATION share/licenses/${QIMEN_INSTALL_PACKAGE_NAME})
install(DIRECTORY licenses/ DESTINATION share/licenses/${QIMEN_INSTALL_PACKAGE_NAME})
