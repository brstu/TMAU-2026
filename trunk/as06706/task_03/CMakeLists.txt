cmake_minimum_required(VERSION 3.16)

# Лабораторная работа №3: ПИД-регулятор, режимы симуляции, Doxygen.
project(TMAU_Task03_Variant2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TMAU_BUILD_TESTS "Собрать модульные тесты Google Test" ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

add_subdirectory(src)

if(TMAU_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()
