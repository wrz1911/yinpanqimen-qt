add_subdirectory(unit)

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME qimen_abi_docs
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/check_abi_docs.py --check)
    set_tests_properties(qimen_abi_docs PROPERTIES
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endif()

if(TARGET qimen_app)
    add_subdirectory(app)
    foreach(pan RANGE 1 6)
        add_test(NAME qimen_ui_smoke_${pan}
                 COMMAND qimen_app --pan ${pan}
                         --screenshot ${CMAKE_BINARY_DIR}/ui-smoke-${pan}.png)
        set_tests_properties(qimen_ui_smoke_${pan} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            TIMEOUT 30)
    endforeach()
    add_test(NAME qimen_ui_smoke_mini_full
             COMMAND qimen_app --mini --toggle-full
                     --screenshot ${CMAKE_BINARY_DIR}/ui-smoke-mini-full.png)
    set_tests_properties(qimen_ui_smoke_mini_full PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 30)
endif()
