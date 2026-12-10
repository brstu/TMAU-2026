cmake_minimum_required(VERSION 3.10)

project(ControlModels_as06810 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Позволяет собрать проект и напрямую из папки src
file(GLOB PROJECT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

add_executable(ControlModels_as06810 ${PROJECT_SOURCES})

if(MSVC)
    target_compile_options(ControlModels_as06810 PRIVATE /W4 /utf-8)
else()
    target_compile_options(ControlModels_as06810 PRIVATE -Wall -Wextra)
endif()
