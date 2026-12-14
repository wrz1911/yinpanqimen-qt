# 开发期原型：默认不构建，由根 CMake 的 QIMEN_BUILD_* 开关控制。

if(QIMEN_BUILD_TEXT_PROBE)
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
endif()

if(QIMEN_BUILD_WAYLAND_VULKAN_PROBE)
    find_package(Qt6 REQUIRED COMPONENTS Gui Widgets)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(WAYLAND REQUIRED IMPORTED_TARGET wayland-client)
    pkg_check_modules(VULKAN REQUIRED IMPORTED_TARGET vulkan)

    qt_add_executable(wayland_vulkan_probe wayland_vulkan_probe.cpp)
    target_link_libraries(wayland_vulkan_probe PRIVATE
        Qt6::Gui
        PkgConfig::WAYLAND
        PkgConfig::VULKAN)
    target_compile_definitions(wayland_vulkan_probe PRIVATE VK_USE_PLATFORM_WAYLAND_KHR)
    target_compile_features(wayland_vulkan_probe PRIVATE cxx_std_26)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(wayland_vulkan_probe PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    qt_add_executable(wayland_layering_probe wayland_layering_probe.cpp)
    target_link_libraries(wayland_layering_probe PRIVATE
        Qt6::Widgets
        PkgConfig::WAYLAND)
    target_compile_features(wayland_layering_probe PRIVATE cxx_std_26)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(wayland_layering_probe PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    qt_add_executable(wayland_vulkan_visual_probe wayland_vulkan_visual_probe.cpp)
    target_link_libraries(wayland_vulkan_visual_probe PRIVATE
        Qt6::Widgets
        PkgConfig::WAYLAND
        PkgConfig::VULKAN)
    target_compile_definitions(wayland_vulkan_visual_probe PRIVATE VK_USE_PLATFORM_WAYLAND_KHR)
    target_compile_features(wayland_vulkan_visual_probe PRIVATE cxx_std_26)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(wayland_vulkan_visual_probe PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()
