cmake_minimum_required(VERSION 3.15)

project(as06806_task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TMAU_ENABLE_COVERAGE "Enable gcov coverage instrumentation" OFF)
option(TMAU_BUILD_TESTS "Build GoogleTest unit tests" ON)

add_subdirectory(src)
if(TMAU_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()
