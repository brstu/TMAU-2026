# Позволяет открыть папку src как самостоятельный CMake-проект.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.5.0)
    project(ControlModelsLab1 LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
endif()

add_library(control_models_core STATIC
    MemoryInputModel.cpp
    SqrtModulatedModel.cpp
    EulerDecayModel.cpp
    Excitation.cpp
    Simulation.cpp
    Report.cpp
)

target_include_directories(control_models_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)
target_compile_features(control_models_core PUBLIC cxx_std_17)

add_executable(ControlModels main.cpp)
target_link_libraries(ControlModels PRIVATE control_models_core)

foreach(target control_models_core ControlModels)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()
