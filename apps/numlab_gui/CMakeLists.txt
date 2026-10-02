find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(numlab_gui main.cpp)
target_link_libraries(numlab_gui PRIVATE numlab::linalg Qt6::Widgets)
numlab_enable_warnings(numlab_gui)
