cmake_minimum_required(VERSION 3.10)
project(task_04 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(task_04 main.cpp)

enable_testing()
add_test(NAME task_04_run COMMAND task_04)
