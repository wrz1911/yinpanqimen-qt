# 无头模式：纯 C++/libqimen，不链接 Qt，也不使用离屏或软件渲染。
# Agent 自维护选项；用户不参与其文档、功能特性、注释与评审。
add_library(qimen_headless_core STATIC
    headless.cpp
    json.cpp
    raw_json.cpp)
target_include_directories(qimen_headless_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(qimen_headless_core PUBLIC qimen)
target_compile_features(qimen_headless_core PUBLIC cxx_std_26)
set_target_properties(qimen_headless_core PROPERTIES AUTORCC OFF)
qimen_enable_warnings(qimen_headless_core)

add_executable(qimen_headless main.cpp)
target_link_libraries(qimen_headless PRIVATE qimen_headless_core)
target_compile_features(qimen_headless PRIVATE cxx_std_26)
set_target_properties(qimen_headless PROPERTIES AUTORCC OFF AUTOMOC OFF)
qimen_enable_warnings(qimen_headless)

install(TARGETS qimen_headless RUNTIME DESTINATION bin)
