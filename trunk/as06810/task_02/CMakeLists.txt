cmake_minimum_required(VERSION 3.16)

project(as06810_lab2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# gcov instrumentation is used only when the build is performed by GCC/Clang.
option(AS06810_COVERAGE "Build with gcov/llvm-cov instrumentation" OFF)
if(AS06810_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

add_subdirectory(src)

enable_testing()
add_subdirectory(test)
