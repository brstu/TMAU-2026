cmake_minimum_required(VERSION 3.15)

add_library(as06811_core STATIC
    LinearModels.cpp
    NonLinearModels.cpp
    DiffEquations.cpp
    StabilityAnalyzer.cpp
    SimulationRunner.cpp
    InteractiveCli.cpp
)

target_include_directories(as06811_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(as06811_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(as06811_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06811_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TMAU_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(as06811_core PRIVATE --coverage -O0 -g)
    target_link_options(as06811_core PUBLIC --coverage)
endif()

add_executable(task_02_as06811 main.cpp)
set_target_properties(task_02_as06811 PROPERTIES OUTPUT_NAME task_02)
target_link_libraries(task_02_as06811 PRIVATE as06811_core)

if(MSVC)
    target_compile_options(task_02_as06811 PRIVATE /W4 /utf-8)
else()
    target_compile_options(task_02_as06811 PRIVATE -Wall -Wextra -Wpedantic)
endif()
