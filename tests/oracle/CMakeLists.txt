find_package(Qt6 REQUIRED COMPONENTS Core)

add_executable(qimen_rule_oracle_tests oracle_tests.cpp)
target_link_libraries(qimen_rule_oracle_tests PRIVATE Qt6::Core qimen)
target_compile_definitions(qimen_rule_oracle_tests PRIVATE
    QIMEN_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
qimen_enable_warnings(qimen_rule_oracle_tests)
add_test(NAME qimen_rule_oracle_tests COMMAND qimen_rule_oracle_tests)
set_tests_properties(qimen_rule_oracle_tests PROPERTIES LABELS core)
