# tyme 公共源文件清单；主项目与独立构建共同引用，避免两处漂移。
set(TYME_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(TYME_SOURCES
    "${TYME_SOURCE_DIR}/core/core.cpp"
    "${TYME_SOURCE_DIR}/core/loop_types.cpp"
    "${TYME_SOURCE_DIR}/core/util.cpp"
    "${TYME_SOURCE_DIR}/core/nutation2000b.cpp"
    "${TYME_SOURCE_DIR}/calendar/misc.cpp"
    "${TYME_SOURCE_DIR}/calendar/lunar.cpp"
    "${TYME_SOURCE_DIR}/calendar/solar.cpp"
    "${TYME_SOURCE_DIR}/internal/cache.cpp"
    "${TYME_SOURCE_DIR}/bazi/bazi.cpp"
    "${TYME_SOURCE_DIR}/bazi/bazi_shensha.cpp"
    "${TYME_SOURCE_DIR}/culture/optional.cpp")
