find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
include("${CMAKE_SOURCE_DIR}/app/ui_common.cmake")

add_executable(qimen_ui_interaction_tests
    test_ui_interaction.cpp
    ${QIMEN_UI_COMMON_SOURCES}
)

target_link_libraries(qimen_ui_interaction_tests PRIVATE
    Qt6::Test
    Qt6::Widgets
    qimen)

target_include_directories(qimen_ui_interaction_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/app
    ${CMAKE_SOURCE_DIR}/app/dialogs
    ${CMAKE_SOURCE_DIR}/app/panels
    ${CMAKE_SOURCE_DIR}/app/render
    ${CMAKE_SOURCE_DIR}/app/services
    ${CMAKE_SOURCE_DIR}/app/theme)

qimen_enable_warnings(qimen_ui_interaction_tests)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(QIMEN_TEST_SYSTEMD REQUIRED IMPORTED_TARGET libsystemd>=262)
    target_sources(qimen_ui_interaction_tests PRIVATE
        ${CMAKE_SOURCE_DIR}/app/services/instance_server.cpp
        ${CMAKE_SOURCE_DIR}/app/services/instance_server.h)
    target_link_libraries(qimen_ui_interaction_tests PRIVATE
        PkgConfig::QIMEN_TEST_SYSTEMD)
    target_compile_definitions(qimen_ui_interaction_tests PRIVATE QIMEN_HAS_VARLINK=1)
endif()

# 不注册为 CTest：该测试必须在真实 Wayland 会话中按需运行，
# 由 tools/test_on_demand.sh desktop（tools/desktop_test.py）启动并负责
# 隔离 HOME/XDG 环境。离屏环境已删除，避免用 offscreen 代替用户桌面。
