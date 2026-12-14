if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "tests/fuzz 需要 Clang/libFuzzer")
endif()

find_package(Qt6 REQUIRED COMPONENTS Core)

# 只对核心库启用覆盖插桩；fuzz 可执行文件再提供 libFuzzer main。
foreach(lib IN ITEMS tyme qimen)
    target_compile_options(${lib} PRIVATE
        -fsanitize=fuzzer-no-link,address,undefined -fno-omit-frame-pointer)
endforeach()

function(qimen_add_fuzzer target)
    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE qimen)
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/app)
    target_compile_options(${target} PRIVATE
        -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer)
    target_link_options(${target} PRIVATE -fsanitize=fuzzer,address,undefined)
    qimen_enable_warnings(${target})
endfunction()

qimen_add_fuzzer(qimen_fuzz_parse_gongli fuzz_parse_gongli.cpp)

add_executable(qimen_fuzz_history_json
    fuzz_history_json.cpp
    ${CMAKE_SOURCE_DIR}/app/services/history_store.cpp
    ${CMAKE_SOURCE_DIR}/app/services/app_paths.cpp)
target_include_directories(qimen_fuzz_history_json PRIVATE
    ${CMAKE_SOURCE_DIR}/app ${CMAKE_SOURCE_DIR}/app/services)
target_link_libraries(qimen_fuzz_history_json PRIVATE Qt6::Core qimen)
target_compile_options(qimen_fuzz_history_json PRIVATE
    -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer)
target_link_options(qimen_fuzz_history_json PRIVATE
    -fsanitize=fuzzer,address,undefined)
qimen_enable_warnings(qimen_fuzz_history_json)
