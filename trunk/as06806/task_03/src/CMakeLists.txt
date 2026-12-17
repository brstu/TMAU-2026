cmake_minimum_required(VERSION 3.15)

add_library(as06806_task03_lib STATIC
    LinearModel19.cpp
    NonlinearModel21.cpp
    ODEModel33.cpp
    PidController.cpp
    ClosedLoopSimulator.cpp
    ConsoleApp.cpp
)

target_include_directories(as06806_task03_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(as06806_task03_lib PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(as06806_task03_lib PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06806_task03_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TMAU_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(as06806_task03_lib PRIVATE --coverage -O0 -g)
    target_link_options(as06806_task03_lib PUBLIC --coverage)
endif()

add_executable(task_03_as06806 main.cpp)
set_target_properties(task_03_as06806 PROPERTIES OUTPUT_NAME task_03)
target_link_libraries(task_03_as06806 PRIVATE as06806_task03_lib)

if(MSVC)
    target_compile_options(task_03_as06806 PRIVATE /W4 /utf-8)
else()
    target_compile_options(task_03_as06806 PRIVATE -Wall -Wextra -Wpedantic)
endif()
