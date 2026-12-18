
cmake_minimum_required(VERSION 3.16)

add_library(task03_core
    Model.cpp
    StabilityAnalyzer.cpp
    PIDController.cpp
    Simulation.cpp
)

target_include_directories(task03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_options(task03_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)

add_executable(pid_simulator main.cpp)
target_link_libraries(pid_simulator PRIVATE task03_core)
