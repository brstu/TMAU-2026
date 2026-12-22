cmake_minimum_required(VERSION 3.14)
project(Task03_Variant14 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TMAU_ENABLE_COVERAGE "Включение покрытия кода" OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -O0 -g)
    if(MINGW)
        add_link_options(-static)
    endif()
    if(TMAU_ENABLE_COVERAGE)
        add_compile_options(--coverage)
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")
    endif()
endif()

add_library(task03_lib
    models.h
    models.cpp
    pid_regulator.h
    pid_regulator.cpp
    simulator.h
    simulator.cpp
)

add_executable(task_03 main.cpp)
target_link_libraries(task_03 PRIVATE task03_lib)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(unit_tests
    ../test/test_main.cpp
    ../test/test_models.cpp
    ../test/test_pid.cpp
    ../test/test_simulator.cpp
)

target_link_libraries(unit_tests PRIVATE
    task03_lib
    gtest
    gmock
)

include(GoogleTest)
gtest_discover_tests(unit_tests)