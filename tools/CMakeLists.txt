# 开发期文本栈原型：默认不构建，需 -DQIMEN_BUILD_TEXT_PROBE=ON。
find_package(Qt6 REQUIRED COMPONENTS Gui)
find_package(PkgConfig REQUIRED)
pkg_check_modules(HARFBUZZ REQUIRED IMPORTED_TARGET harfbuzz)
pkg_check_modules(FREETYPE REQUIRED IMPORTED_TARGET freetype2)
pkg_check_modules(FONTCONFIG REQUIRED IMPORTED_TARGET fontconfig)

qt_add_executable(native_text_probe native_text_probe.cpp)

target_link_libraries(native_text_probe PRIVATE
    Qt6::Gui
    PkgConfig::HARFBUZZ
    PkgConfig::FREETYPE
    PkgConfig::FONTCONFIG)

target_compile_features(native_text_probe PRIVATE cxx_std_26)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(native_text_probe PRIVATE -Wall -Wextra -Wpedantic)
endif()
