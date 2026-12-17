cmake_minimum_required(VERSION 3.16)

project(PIDController)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Подключение Google Test
include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/heads/main.zip
)

FetchContent_MakeAvailable(googletest)

# Основная программа
add_executable(PIDController
    src/main.cpp
    src/Model.cpp
    src/PIDController.cpp
    src/Simulation.cpp
)

target_include_directories(PIDController PRIVATE src)

# Тесты
enable_testing()

add_executable(PIDTests
    test/test.cpp
    src/Model.cpp
    src/PIDController.cpp
)

target_include_directories(PIDTests PRIVATE src)

target_link_libraries(PIDTests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(PIDTests)