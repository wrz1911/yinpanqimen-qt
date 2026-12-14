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

add_test(NAME qimen_ui_interaction_tests COMMAND qimen_ui_interaction_tests)
set(QIMEN_UI_TEST_HOME "${CMAKE_CURRENT_BINARY_DIR}/test-home")
file(MAKE_DIRECTORY "${QIMEN_UI_TEST_HOME}/home" "${QIMEN_UI_TEST_HOME}/data"
                    "${QIMEN_UI_TEST_HOME}/config" "${QIMEN_UI_TEST_HOME}/runtime")
set_tests_properties(qimen_ui_interaction_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;HOME=${QIMEN_UI_TEST_HOME}/home;XDG_DATA_HOME=${QIMEN_UI_TEST_HOME}/data;XDG_CONFIG_HOME=${QIMEN_UI_TEST_HOME}/config;XDG_RUNTIME_DIR=${QIMEN_UI_TEST_HOME}/runtime"
    TIMEOUT 120)
