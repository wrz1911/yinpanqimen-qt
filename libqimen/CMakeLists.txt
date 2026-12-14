# libqimen：纯 C++ 核心库（无 Qt），产物 libqimen.a / qimen.lib
add_library(qimen STATIC
    src/util/utf8.cpp
    src/util/format.cpp
    src/contract_runtime.cpp
    src/constants/names.cpp
    src/content/data.cpp
    src/content/detail_formatter.cpp
    src/constants/wuxing.cpp
    src/constants/sihai.cpp
    src/constants/bashen.cpp
    src/constants/changsheng.cpp
    src/constants/tianmendihu.cpp
    src/model/palace_data.cpp
    src/model/chart_data.cpp
    src/time/tyme_bridge.cpp
    src/time/bazi_bridge.cpp
    src/engine/chart_engine.cpp
    src/engine/auxiliary.cpp
    src/engine/chart_data_factory.cpp
    src/engine/shanxiang.cpp
    src/engine/chuanren.cpp
    src/engine/bazi.cpp
    src/engine/shensha.cpp
    src/engine/mingli.cpp
    src/engine/xinpan.cpp
    src/engine/jinkou.cpp
    src/analysis/mingli_view.cpp
    src/engine/jinkou_shensha.cpp
)

add_library(Qimen::Core ALIAS qimen)

target_include_directories(qimen
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_compile_features(qimen PUBLIC cxx_std_26)

# 内置 tyme4cpp：直接编静态库，不启用其 tests / SHARED 目标
add_library(tyme STATIC
    third_party/tyme4cpp/tyme/core/core.cpp
    third_party/tyme4cpp/tyme/core/loop_types.cpp
    third_party/tyme4cpp/tyme/core/util.cpp
    third_party/tyme4cpp/tyme/calendar/misc.cpp
    third_party/tyme4cpp/tyme/calendar/lunar.cpp
    third_party/tyme4cpp/tyme/calendar/solar.cpp
    third_party/tyme4cpp/tyme/internal/cache.cpp
    third_party/tyme4cpp/tyme/bazi/bazi.cpp
    third_party/tyme4cpp/tyme/bazi/bazi_shensha.cpp
    third_party/tyme4cpp/tyme/culture/optional.cpp)
target_include_directories(tyme PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/tyme4cpp)
target_compile_features(tyme PUBLIC cxx_std_26)
target_link_libraries(qimen PUBLIC tyme)

# 内置 tyme4cpp fork 与主项目一致，按 C++26 编译。
set_target_properties(tyme PROPERTIES
    CXX_STANDARD 26
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF)

# 历法数学只使用返回值，不检查 errno；允许编译器做等价的 libm 优化。
target_compile_options(tyme PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-fno-math-errno>)

# ── C++26 实验特性探测（GCC 16+）──────────────────────────────────────────
# 反射：GCC 需 -std=c++26 -freflection；Clang 23 上游尚未实现；MSVC 无。
# 契约：GCC 需 -std=c++26 -fcontracts；Clang 23 上游无。
include(CheckCXXSourceCompiles)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(_qimen_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")

    set(CMAKE_REQUIRED_FLAGS "-std=c++26 -freflection")
    check_cxx_source_compiles([=[
        #include <meta>
        enum class E { A };
        constexpr auto x = ^^E;
        int main() { return std::meta::display_string_of(x).empty() ? 1 : 0; }
    ]=] QIMEN_HAS_REFLECTION)

    set(CMAKE_REQUIRED_FLAGS "-std=c++26 -fcontracts")
    check_cxx_source_compiles([=[
        int f(int x) pre(x > 0) { return x; }
        int main() { return f(1) == 1 ? 0 : 1; }
    ]=] QIMEN_HAS_CONTRACTS)

    set(CMAKE_REQUIRED_FLAGS "${_qimen_saved_required_flags}")

    if(QIMEN_HAS_REFLECTION)
        target_compile_options(qimen PUBLIC
            $<$<COMPILE_LANGUAGE:CXX>:-freflection>)
        target_compile_definitions(qimen PUBLIC QIMEN_HAS_REFLECTION=1)
        message(STATUS "libqimen: C++26 reflection enabled (-freflection)")
    endif()

    if(QIMEN_HAS_CONTRACTS)
        target_compile_options(qimen PRIVATE -fcontracts)
        target_compile_definitions(qimen PRIVATE QIMEN_HAS_CONTRACTS=1)
        message(STATUS "libqimen: C++26 contracts enabled (-fcontracts)")
    endif()
endif()

qimen_enable_warnings(qimen)
qimen_enable_warnings(tyme)
