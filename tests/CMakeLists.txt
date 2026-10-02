add_executable(numlab_core_tests core/matrix_test.cpp)
target_link_libraries(numlab_core_tests PRIVATE numlab::core)

add_executable(numlab_template_tests core/matrix_template_test.cpp)
target_link_libraries(numlab_template_tests PRIVATE numlab::core)

add_executable(numlab_multiply_tests core/matrix_multiply_test.cpp)
target_link_libraries(numlab_multiply_tests PRIVATE numlab::core)

add_executable(numlab_gaussian_tests linalg/gaussian_test.cpp)
target_link_libraries(numlab_gaussian_tests PRIVATE numlab::linalg)

add_executable(numlab_augmented_tests linalg/augmented_test.cpp)
target_link_libraries(numlab_augmented_tests PRIVATE numlab::linalg)

add_executable(numlab_determinant_tests linalg/determinant_test.cpp)
target_link_libraries(numlab_determinant_tests PRIVATE numlab::linalg)

add_executable(numlab_solve_tests linalg/solve_test.cpp)
target_link_libraries(numlab_solve_tests PRIVATE numlab::linalg)

add_executable(numlab_nonfinite_tests linalg/nonfinite_input_test.cpp)
target_link_libraries(numlab_nonfinite_tests PRIVATE numlab::linalg)

add_executable(numlab_lu_tests linalg/lu_test.cpp)
target_link_libraries(numlab_lu_tests PRIVATE numlab::linalg)

if(MINGW)
    # Use the runtime belonging to this compiler when multiple MinGW installs exist.
    get_filename_component(numlab_compiler_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    string(REPLACE ";" "\\;" numlab_test_path "${numlab_compiler_bin};$ENV{PATH}")
endif()

foreach(target IN ITEMS numlab_core_tests numlab_template_tests numlab_multiply_tests numlab_gaussian_tests numlab_augmented_tests numlab_determinant_tests numlab_solve_tests numlab_nonfinite_tests numlab_lu_tests)
    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    numlab_enable_warnings(${target})
    add_test(NAME ${target} COMMAND ${target})
    if(MINGW)
        set_tests_properties(${target} PROPERTIES ENVIRONMENT "PATH=${numlab_test_path}")
    endif()
endforeach()

set_tests_properties(numlab_core_tests numlab_template_tests numlab_multiply_tests PROPERTIES LABELS core)
set_tests_properties(numlab_gaussian_tests numlab_augmented_tests numlab_determinant_tests numlab_solve_tests numlab_nonfinite_tests numlab_lu_tests PROPERTIES LABELS linalg)

add_custom_target(numlab_tests
    DEPENDS numlab_core_tests numlab_template_tests numlab_multiply_tests numlab_gaussian_tests numlab_augmented_tests numlab_determinant_tests numlab_solve_tests numlab_nonfinite_tests numlab_lu_tests
)
