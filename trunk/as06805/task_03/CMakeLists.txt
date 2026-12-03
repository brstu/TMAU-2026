cmake_minimum_required(VERSION 3.15)

# Корневой файл самостоятельной сборки лабораторной работы №3.
# В общем CMake-проекте репозитория подключается только src/CMakeLists.txt,
# поэтому имена целей имеют префикс as06805_ и не пересекаются с ЛР №2.
project(TMAU_Task03_PidControl LANGUAGES CXX)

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
