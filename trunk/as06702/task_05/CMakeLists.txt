cmake_minimum_required(VERSION 3.10)
project(task_05_bugs CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(bugs_demo main.cpp)

enable_testing()
add_test(NAME bugs_demo_run COMMAND bugs_demo)
set_tests_properties(bugs_demo_run PROPERTIES PASS_REGULAR_EXPRESSION "Всего исправлено")
