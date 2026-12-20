cmake_minimum_required(VERSION 3.20)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
project(TMAU_Lab3 VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(tmau_core INTERFACE)
target_include_directories(tmau_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(MSVC)
    target_compile_options(tmau_core INTERFACE /utf-8 /W4)
else()
    target_compile_options(tmau_core INTERFACE -Wall -Wextra -Wpedantic)
endif()

add_executable(TMAU_Lab3 src/main.cpp)
target_link_libraries(TMAU_Lab3 PRIVATE tmau_core)
# The plotting script is copied next to the application build and accessed using
# this absolute CMake-configured path, including when launched from VS Code.
configure_file(src/plot.py "${CMAKE_CURRENT_BINARY_DIR}/plot.py" COPYONLY)
target_compile_definitions(TMAU_Lab3 PRIVATE
    PLOT_SCRIPT="${CMAKE_CURRENT_BINARY_DIR}/plot.py")

include(CTest)
if(BUILD_TESTING)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_Declare(googletest
            URL "https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip"
            URL_HASH SHA256=f179ec217f9b3b3f3c6e8b02d3e7eda997b49e4ce26d6b235c9053bec9c0bf9f)
        FetchContent_MakeAvailable(googletest)
    endif()
    add_executable(TMAU_Lab3_tests
        test/test_models.cpp
        test/test_stability.cpp
        test/PIDTests.cpp
        test/SimulationTests.cpp)
    target_link_libraries(TMAU_Lab3_tests PRIVATE tmau_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(TMAU_Lab3_tests)
    add_test(NAME MenuFixedSmoke
        COMMAND ${CMAKE_COMMAND}
            "-DAPP=$<TARGET_FILE:TMAU_Lab3>"
            "-DINPUT_FILE=${CMAKE_CURRENT_SOURCE_DIR}/test/menu_fixed.txt"
            "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/menu_fixed"
            "-DEXPECTED_ROWS=9"
            "-DEXPECTED_FILE=result_1.4_1.csv"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/test/MenuSmoke.cmake")
    add_test(NAME MenuToleranceSmoke
        COMMAND ${CMAKE_COMMAND}
            "-DAPP=$<TARGET_FILE:TMAU_Lab3>"
            "-DINPUT_FILE=${CMAKE_CURRENT_SOURCE_DIR}/test/menu_tolerance.txt"
            "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/menu_tolerance"
            "-DEXPECTED_ROWS=32"
            "-DEXPECTED_FILE=result_1.4_1.csv"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/test/MenuSmoke.cmake")
    add_test(NAME ExamplesSmoke
        COMMAND TMAU_Lab3 --examples "${CMAKE_CURRENT_BINARY_DIR}/example_smoke")
endif()
