cmake_minimum_required(VERSION 3.10)
project(task_04_check CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(check_demo main.cpp)
if(NOT MSVC)
    target_compile_options(check_demo PRIVATE -Wall -Wextra)
endif()

enable_testing()
add_test(NAME check_demo_run COMMAND check_demo)
