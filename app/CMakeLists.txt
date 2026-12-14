qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

qt_add_executable(qimen_app
    main.cpp
    theme/theme.cpp
    services/history_store.cpp
    theme/theme.h
    panels/time_selector.cpp
    dialogs/xinpan_dialog.cpp
    dialogs/chuanren_dialog.cpp
    dialogs/detail_dialog.cpp
    dialogs/help_dialog.cpp
    dialogs/help_dialog.h
    assets/app.qrc
    dialogs/term_dialog.cpp
    dialogs/message_dialog.cpp
    dialogs/message_dialog.h
    dialogs/text_input_dialog.cpp
    dialogs/text_input_dialog.h
    panels/time_selector.h
    panels/native_button_row.cpp
    panels/native_button_row.h
    panels/native_menu.cpp
    panels/native_menu.h
    panels/native_list.cpp
    panels/native_list.h
    panels/native_tab_bar.cpp
    panels/native_tab_bar.h
    panels/native_tab_view.cpp
    panels/native_tab_view.h
    panels/native_combo_box.cpp
    panels/native_combo_box.h
    services/session_controller.cpp
    services/session_controller.h
    render/board_widget.cpp
    render/board_widget.h
    main_window.cpp
    main_window.h
    services/app_paths.cpp
    services/app_paths.h
    panels/tool_button.cpp
    panels/tool_button.h
    render/mingli_view.cpp
    render/mingli_view.h
    render/software_backdrop.cpp
    render/software_backdrop.h
    render/backdrop_image.cpp
    render/backdrop_image.h
    render/mingli_tables.cpp
    render/mingli_tables.h
    panels/pillar_strip.cpp
    panels/pillar_strip.h
    panels/info_rows.cpp
    panels/info_rows.h
    render/native_text_view.cpp
    render/native_text_view.h
    theme/native_style.cpp
    theme/native_style.h
    theme/label_role_filter.cpp
    theme/label_role_filter.h
    panels/jinkou_view.cpp
    panels/jinkou_view.h
    render/native_document.h
    render/typography.h
    render/text_shadow.h
    render/motion.h
    panels/nav_indicator.cpp
    panels/nav_indicator.h
)

target_link_libraries(qimen_app PRIVATE
    Qt6::Widgets
    qimen)

target_include_directories(qimen_app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/dialogs
    ${CMAKE_CURRENT_SOURCE_DIR}/panels
    ${CMAKE_CURRENT_SOURCE_DIR}/render
    ${CMAKE_CURRENT_SOURCE_DIR}/services
    ${CMAKE_CURRENT_SOURCE_DIR}/theme)
qimen_enable_warnings(qimen_app)

set_target_properties(qimen_app PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "YinPanQiMen"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.wrz1911.yinpanqimen"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION})

# Windows：把 .ico 嵌入 exe 资源（文件/任务栏图标）。
if(WIN32)
    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/app.rc.in
                   ${CMAKE_CURRENT_BINARY_DIR}/app.rc @ONLY)
    target_sources(qimen_app PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/app.rc)
endif()

# macOS：把 .icns 放进 .app/Contents/Resources 并写入 Info.plist。
if(APPLE)
    set(APP_ICON ${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/app.icns)
    set_source_files_properties(${APP_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(qimen_app PRIVATE ${APP_ICON})
    # Qt/CMake 自动生成的 Info.plist 在重建目录时会退化成 phony 目标，
    # 导致 .app 缺 Info.plist（Finder 无图标）。显式生成并 POST_BUILD 放入 bundle。
    set(BUNDLE_INFO_PLIST "${CMAKE_CURRENT_BINARY_DIR}/Info.plist")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in" "${BUNDLE_INFO_PLIST}" @ONLY)
    set_target_properties(qimen_app PROPERTIES
        MACOSX_BUNDLE_ICON_FILE app.icns
        MACOSX_BUNDLE_INFO_PLIST "${BUNDLE_INFO_PLIST}")
    add_custom_command(TARGET qimen_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${BUNDLE_INFO_PLIST}"
                "$<TARGET_BUNDLE_DIR:qimen_app>/Contents/Info.plist"
        VERBATIM)
endif()

if(QIMEN_CONSOLE_EXECUTABLE)
    set_target_properties(qimen_app PROPERTIES WIN32_EXECUTABLE FALSE)
endif()

# Windows GUI 入口：不链接 Qt6EntryPoint（Qt 的 CMake 在
# WIN32_EXECUTABLE 为真时会自动链接它，而它引用的 __imp___argc 在
# mingw-w64 CRT 14 中已不存在）。改用 app/win_main.cpp 里的 WinMain。
if(WIN32 AND NOT QIMEN_CONSOLE_EXECUTABLE)
    target_sources(qimen_app PRIVATE win_main.cpp)
    target_link_libraries(qimen_app PRIVATE shell32)
    set_target_properties(qimen_app PROPERTIES QT_NO_ENTRYPOINT TRUE)
endif()

# Linux 专属：Wayland 原生 Vulkan 子表面背景；xcb 保留 Qt RHI fallback。
# 单实例使用 sd-varlink + sd-event/systemd user socket。
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # 强制系统集成基线：单实例使用 sd-varlink + sd-event，
    # 构建阶段即要求 systemd 262 / libsystemd 262。
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SYSTEMD REQUIRED IMPORTED_TARGET libsystemd>=262)

    # 强制实验路径：Linux 构建必须包含 Vulkan/RHI 背景与依赖，
    # 不允许用 -DQIMEN_VULKAN_BACKDROP=OFF 排除。运行时仍可用
    # QIMEN_VULKAN=0 临时回退 SoftwareBackdrop（仅诊断）。
    set(QIMEN_VULKAN_BACKDROP ON CACHE BOOL
        "Use Qt RHI/Vulkan backdrop on Linux (forced ON)" FORCE)
    if(QIMEN_VULKAN_BACKDROP)
        find_package(Qt6 REQUIRED COMPONENTS ShaderTools ShaderToolsTools GuiPrivate)
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(WAYLAND REQUIRED IMPORTED_TARGET wayland-client)
        pkg_check_modules(VULKAN REQUIRED IMPORTED_TARGET vulkan)
        pkg_check_modules(WAYLAND_PROTOCOLS REQUIRED wayland-protocols)
        pkg_get_variable(WAYLAND_PROTOCOLS_DIR wayland-protocols pkgdatadir)
        find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)
        enable_language(C)

        set(QIMEN_PROTOCOL_DIR "${CMAKE_CURRENT_BINARY_DIR}/wayland-protocols")
        set(QIMEN_VIEWPORTER_XML
            "${WAYLAND_PROTOCOLS_DIR}/stable/viewporter/viewporter.xml")
        set(QIMEN_FRACTIONAL_XML
            "${WAYLAND_PROTOCOLS_DIR}/staging/fractional-scale/fractional-scale-v1.xml")
        if(NOT EXISTS "${QIMEN_VIEWPORTER_XML}" OR NOT EXISTS "${QIMEN_FRACTIONAL_XML}")
            message(FATAL_ERROR
                "缺少 viewporter/fractional-scale 协议：${WAYLAND_PROTOCOLS_DIR}")
        endif()
        add_custom_command(
            OUTPUT
                "${QIMEN_PROTOCOL_DIR}/viewporter-client-protocol.h"
                "${QIMEN_PROTOCOL_DIR}/viewporter-protocol.c"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${QIMEN_PROTOCOL_DIR}"
            COMMAND ${WAYLAND_SCANNER} client-header
                "${QIMEN_VIEWPORTER_XML}"
                "${QIMEN_PROTOCOL_DIR}/viewporter-client-protocol.h"
            COMMAND ${WAYLAND_SCANNER} private-code
                "${QIMEN_VIEWPORTER_XML}"
                "${QIMEN_PROTOCOL_DIR}/viewporter-protocol.c"
            DEPENDS "${QIMEN_VIEWPORTER_XML}"
            VERBATIM)
        add_custom_command(
            OUTPUT
                "${QIMEN_PROTOCOL_DIR}/fractional-scale-v1-client-protocol.h"
                "${QIMEN_PROTOCOL_DIR}/fractional-scale-v1-protocol.c"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${QIMEN_PROTOCOL_DIR}"
            COMMAND ${WAYLAND_SCANNER} client-header
                "${QIMEN_FRACTIONAL_XML}"
                "${QIMEN_PROTOCOL_DIR}/fractional-scale-v1-client-protocol.h"
            COMMAND ${WAYLAND_SCANNER} private-code
                "${QIMEN_FRACTIONAL_XML}"
                "${QIMEN_PROTOCOL_DIR}/fractional-scale-v1-protocol.c"
            DEPENDS "${QIMEN_FRACTIONAL_XML}"
            VERBATIM)
        target_sources(qimen_app PRIVATE render/backdrop_widget.cpp render/backdrop_widget.h)
        target_sources(qimen_app PRIVATE
            render/wayland_vulkan_backdrop.cpp
            render/wayland_vulkan_backdrop.h
            "${QIMEN_PROTOCOL_DIR}/viewporter-client-protocol.h"
            "${QIMEN_PROTOCOL_DIR}/viewporter-protocol.c"
            "${QIMEN_PROTOCOL_DIR}/fractional-scale-v1-client-protocol.h"
            "${QIMEN_PROTOCOL_DIR}/fractional-scale-v1-protocol.c")
        target_include_directories(qimen_app PRIVATE "${QIMEN_PROTOCOL_DIR}")
        target_link_libraries(qimen_app PRIVATE
            Qt6::GuiPrivate
            PkgConfig::WAYLAND
            PkgConfig::VULKAN)
        target_compile_definitions(qimen_app PRIVATE QIMEN_VULKAN_BACKDROP=1)
        qt6_add_shaders(qimen_app "qimen_backdrop_shaders"
            PREFIX "/"
            FILES assets/shaders/backdrop.vert assets/shaders/backdrop.frag)
    endif()

    # Linux 单实例：sd-varlink + sd-event，第二个实例激活已有窗口。
    target_sources(qimen_app PRIVATE services/instance_server.cpp services/instance_server.h)
    target_link_libraries(qimen_app PRIVATE PkgConfig::SYSTEMD)
    target_compile_definitions(qimen_app PRIVATE QIMEN_HAS_VARLINK=1)

    configure_file(
        "${CMAKE_SOURCE_DIR}/data/linux/systemd/user/qimen-app.service.in"
        "${CMAKE_CURRENT_BINARY_DIR}/qimen-app.service"
        @ONLY)
    install(FILES
        "${CMAKE_SOURCE_DIR}/data/linux/systemd/user/qimen-app.socket"
        "${CMAKE_CURRENT_BINARY_DIR}/qimen-app.service"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/systemd/user)
    install(FILES
        "${CMAKE_SOURCE_DIR}/data/varlink/com.wrz1911.yinpanqimen.Instance.varlink"
        DESTINATION share/yinpanqimen/varlink)
endif()

# Linux 安装：可执行文件（desktop/metainfo/MIME/图标在顶层 CMakeLists 安装）。
install(TARGETS qimen_app RUNTIME DESTINATION bin BUNDLE DESTINATION .)
