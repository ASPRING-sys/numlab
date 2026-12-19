find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(numlab_gui_widgets STATIC matrix_window.cpp)
target_include_directories(numlab_gui_widgets PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(numlab_gui_widgets PUBLIC numlab::linalg Qt6::Widgets)
numlab_enable_warnings(numlab_gui_widgets)

add_executable(numlab_gui WIN32 main.cpp)
target_link_libraries(numlab_gui PRIVATE numlab_gui_widgets)
numlab_enable_warnings(numlab_gui)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(numlab_gui_tests ../../tests/gui/matrix_window_test.cpp)
    target_link_libraries(numlab_gui_tests PRIVATE numlab_gui_widgets Qt6::Test)
    numlab_enable_warnings(numlab_gui_tests)
    add_test(NAME numlab_gui_tests COMMAND numlab_gui_tests)
    add_test(NAME numlab_gui_dark_tests COMMAND numlab_gui_tests --dark)
    set_tests_properties(numlab_gui_tests numlab_gui_dark_tests PROPERTIES
        LABELS gui
        TIMEOUT 30
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
    if(MINGW)
        get_filename_component(numlab_gui_compiler_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
        get_filename_component(numlab_qt_bin "${Qt6_DIR}/../../../bin" ABSOLUTE)
        string(REPLACE ";" "\\;" numlab_gui_test_path
            "${numlab_qt_bin};${numlab_gui_compiler_bin};$ENV{PATH}")
        set_property(TEST numlab_gui_tests APPEND PROPERTY ENVIRONMENT
            "PATH=${numlab_gui_test_path}"
            "QT_PLUGIN_PATH=${numlab_qt_bin}/../plugins")
        set_property(TEST numlab_gui_dark_tests APPEND PROPERTY ENVIRONMENT
            "PATH=${numlab_gui_test_path}"
            "QT_PLUGIN_PATH=${numlab_qt_bin}/../plugins")
    endif()
    add_dependencies(numlab_tests numlab_gui_tests)
endif()
