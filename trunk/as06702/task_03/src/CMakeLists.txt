cmake_minimum_required(VERSION 3.5)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
add_library(pid_core
    model.cpp
    pid_controller.cpp
    simulator.cpp
    csv_writer.cpp
)
target_include_directories(pid_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(pid_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)
add_executable(TiMAY_PID main.cpp)
target_link_libraries(TiMAY_PID PRIVATE pid_core)
