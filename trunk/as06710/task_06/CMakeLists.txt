cmake_minimum_required(VERSION 3.10)
project(task_06_server CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(server_demo main.cpp)
target_compile_definitions(server_demo PRIVATE AUTHOR="Ковалевич М. М.")

enable_testing()
add_test(NAME server_demo_run COMMAND server_demo)
