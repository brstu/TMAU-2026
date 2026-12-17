cmake_minimum_required(VERSION 3.15)
project(task_03_as06716 LANGUAGES CXX)

add_library(task03_as06716_core STATIC
    app.cpp
    console.cpp
    models.cpp
    pid.cpp
    results.cpp
    simulator.cpp
    app.hpp
    console.hpp
    models.hpp
    pid.hpp
    results.hpp
    simulator.hpp)
target_include_directories(task03_as06716_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(task03_as06716_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(task03_as06716_core PUBLIC /W4 /utf-8)
else()
    target_compile_options(task03_as06716_core PUBLIC -Wall -Wextra)
endif()

add_executable(task_03_as06716 main.cpp)
target_link_libraries(task_03_as06716 PRIVATE task03_as06716_core)
target_compile_definitions(task_03_as06716 PRIVATE
    DOC_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../doc"
    PLOT_SCRIPT="${CMAKE_CURRENT_SOURCE_DIR}/plot.py")
