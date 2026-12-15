add_subdirectory(unit)

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME qimen_abi_docs
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/check_abi_docs.py --check)
    set_tests_properties(qimen_abi_docs PROPERTIES
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        LABELS abi)
    add_test(NAME qimen_abi_docs_selftest
             COMMAND ${Python3_EXECUTABLE}
                     ${CMAKE_SOURCE_DIR}/tests/python/test_check_abi_docs.py)
    set_tests_properties(qimen_abi_docs_selftest PROPERTIES
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        LABELS abi)

    if(TARGET qimen_headless)
        add_test(NAME qimen_headless_cli
                 COMMAND ${Python3_EXECUTABLE}
                         ${CMAKE_SOURCE_DIR}/tests/python/test_headless_cli.py
                         $<TARGET_FILE:qimen_headless>)
        set_tests_properties(qimen_headless_cli PROPERTIES
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            LABELS headless)
        if(UNIX AND TARGET qimen_app)
            add_test(NAME qimen_app_headless_cli
                     COMMAND ${Python3_EXECUTABLE}
                             ${CMAKE_SOURCE_DIR}/tests/python/test_headless_cli.py
                             --app $<TARGET_FILE:qimen_app>)
            set_tests_properties(qimen_app_headless_cli PROPERTIES
                WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
                LABELS headless)
        endif()
    endif()
endif()

if(TARGET qimen_app)
    add_subdirectory(app)
    # UI 验收不再走离屏/--screenshot：由 tools/test_on_demand.sh desktop
    # 在真实 Wayland 会话里按需运行（见 docs/TESTING.md）。
    add_subdirectory(ui)
    add_subdirectory(oracle)
endif()
