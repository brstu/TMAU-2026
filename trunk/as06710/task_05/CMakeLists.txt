cmake_minimum_required(VERSION 3.10)
project(task_05_client CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(client_demo main.cpp)
if(NOT MSVC)
    target_compile_options(client_demo PRIVATE -Wall -Wextra)
endif()

enable_testing()
add_test(NAME client_demo_run COMMAND client_demo)
