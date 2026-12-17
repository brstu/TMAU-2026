cmake_minimum_required(VERSION 3.10)

# Библиотека ядра: объекты ЛР №1, ПИД-регулятор, симулятор, метрики и CSV.
# Файл подключается и самостоятельно, и из корневого CMake репозитория.
project(as06805_task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(as06805_pid_core STATIC
    ControlTypes.h
    IPlant.h
    LinearPlant.cpp
    LinearPlant.h
    FrictionPlant.cpp
    FrictionPlant.h
    OdePlant.cpp
    OdePlant.h
    PlantFactory.cpp
    PlantFactory.h
    PidRegulator.cpp
    PidRegulator.h
    Metrics.cpp
    Metrics.h
    Simulation.cpp
    Simulation.h
    CsvExporter.cpp
    CsvExporter.h
    ConsoleTable.cpp
    ConsoleTable.h
    DemoRunner.cpp
    DemoRunner.h
    CommandLine.cpp
    CommandLine.h
)

target_include_directories(as06805_pid_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(as06805_pid_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06805_pid_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(as06805_task_03 main.cpp)
target_link_libraries(as06805_task_03 PRIVATE as06805_pid_core)

if(MSVC)
    target_compile_options(as06805_task_03 PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06805_task_03 PRIVATE -Wall -Wextra -Wpedantic)
endif()
