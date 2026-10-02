cmake_minimum_required(VERSION 3.16)

project(NumLab LANGUAGES CXX)

include(CTest)
option(NUMLAB_BUILD_GUI "Build the existing Qt matrix calculator" OFF)

function(numlab_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(numlab_core INTERFACE)
add_library(numlab::core ALIAS numlab_core)
target_include_directories(numlab_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(numlab_core INTERFACE cxx_std_17)


add_library(numlab_linalg
    src/linalg/gaussian_elimination.cpp
    src/linalg/determinant.cpp
    src/linalg/solve.cpp
    src/linalg/lu.cpp
)
add_library(numlab::linalg ALIAS numlab_linalg)
target_link_libraries(numlab_linalg PUBLIC numlab::core)
numlab_enable_warnings(numlab_linalg)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

if(NUMLAB_BUILD_GUI)
    add_subdirectory(apps/numlab_gui)
endif()
