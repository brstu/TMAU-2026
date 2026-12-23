cmake_minimum_required(VERSION 3.10)
project(task_06_limits CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(limits_demo main.cpp)

enable_testing()
add_test(NAME limits_demo_run COMMAND limits_demo)
