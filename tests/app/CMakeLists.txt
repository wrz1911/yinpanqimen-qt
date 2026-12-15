find_package(Qt6 REQUIRED COMPONENTS Core)

add_executable(qimen_app_tests
    main.cpp
    ${CMAKE_SOURCE_DIR}/app/services/app_paths.cpp
    ${CMAKE_SOURCE_DIR}/app/services/history_store.cpp
    ${CMAKE_SOURCE_DIR}/app/services/session_controller.cpp)

target_include_directories(qimen_app_tests PRIVATE ${CMAKE_SOURCE_DIR}/app)
target_link_libraries(qimen_app_tests PRIVATE Qt6::Core qimen)
set_target_properties(qimen_app_tests PROPERTIES AUTOMOC ON)
qimen_enable_warnings(qimen_app_tests)
add_test(NAME qimen_app_tests COMMAND qimen_app_tests)
set_tests_properties(qimen_app_tests PROPERTIES LABELS app)
