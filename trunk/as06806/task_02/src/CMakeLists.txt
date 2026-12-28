cmake_minimum_required(VERSION 3.15)

add_library(as06806_models STATIC
    LinearModel11.cpp
    LinearModel19.cpp
    NonlinearModel21.cpp
    NonlinearModel22.cpp
    NonlinearModel23.cpp
    ODEModel33.cpp
    SignalGenerator.cpp
    Simulator.cpp
    StabilityAnalyzer.cpp
    ConsoleApp.cpp
)

target_include_directories(as06806_models PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(as06806_models PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(as06806_models PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06806_models PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TMAU_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(as06806_models PRIVATE --coverage -O0 -g)
    target_link_options(as06806_models PUBLIC --coverage)
endif()

add_executable(task_02_as06806 main.cpp)
set_target_properties(task_02_as06806 PROPERTIES OUTPUT_NAME task_02)
target_link_libraries(task_02_as06806 PRIVATE as06806_models)

if(MSVC)
    target_compile_options(task_02_as06806 PRIVATE /W4 /utf-8)
else()
    target_compile_options(task_02_as06806 PRIVATE -Wall -Wextra -Wpedantic)
endif()
