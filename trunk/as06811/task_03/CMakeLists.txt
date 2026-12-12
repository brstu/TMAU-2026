cmake_minimum_required(VERSION 3.16)
project(tmau_as06811_task03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Единая библиотека ядра управления (объекты 1.10, 2.2, 3.4, ПИД и движок контура)
add_library(pid_v10_lib STATIC
    src/ProcessModels.cpp
    src/DiscretePid.cpp
    src/ControlLoopEngine.cpp
    src/TerminalMenu.cpp
)
target_include_directories(pid_v10_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(MSVC)
    target_compile_options(pid_v10_lib PRIVATE /W4 /utf-8)
else()
    target_compile_options(pid_v10_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(pid_v10_app src/app_entry.cpp)
target_link_libraries(pid_v10_app PRIVATE pid_v10_lib)

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    FetchContent_MakeAvailable(googletest)

    add_executable(pid_v10_tests
        test/suite_plants.cpp
        test/suite_pid.cpp
        test/suite_loop.cpp
        test/runner_main.cpp
    )
    target_link_libraries(pid_v10_tests PRIVATE pid_v10_lib GTest::gtest)

    include(GoogleTest)
    gtest_discover_tests(pid_v10_tests)
endif()
    