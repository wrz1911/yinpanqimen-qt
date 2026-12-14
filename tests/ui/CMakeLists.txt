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

add_test(NAME qimen_ui_interaction_tests COMMAND qimen_ui_interaction_tests)
set(QIMEN_UI_TEST_HOME "${CMAKE_CURRENT_BINARY_DIR}/test-home")
file(MAKE_DIRECTORY "${QIMEN_UI_TEST_HOME}/home" "${QIMEN_UI_TEST_HOME}/data"
                    "${QIMEN_UI_TEST_HOME}/config")
set_tests_properties(qimen_ui_interaction_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;HOME=${QIMEN_UI_TEST_HOME}/home;XDG_DATA_HOME=${QIMEN_UI_TEST_HOME}/data;XDG_CONFIG_HOME=${QIMEN_UI_TEST_HOME}/config"
    TIMEOUT 120)
