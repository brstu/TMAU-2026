cmake_minimum_required(VERSION 3.20)
project(TMAU_Lab2 VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_COVERAGE "Enable GCC gcov coverage instrumentation" ON)
option(BUILD_TESTING "Build Google Test unit tests" ON)

add_library(tmau_core INTERFACE)
target_include_directories(tmau_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")

if(MSVC)
    target_compile_options(tmau_core INTERFACE /utf-8)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(tmau_core INTERFACE -Wall -Wextra -Wpedantic)
    if(ENABLE_COVERAGE)
        target_compile_options(tmau_core INTERFACE --coverage -O0 -g)
        target_link_options(tmau_core INTERFACE --coverage)
    endif()
endif()

add_executable(TMAU_Lab2 src/main.cpp)
target_link_libraries(TMAU_Lab2 PRIVATE tmau_core)

if(BUILD_TESTING)
    include(CTest)
    include(FetchContent)
    set(BUILD_GMOCK ON CACHE BOOL "Build Google Mock" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "Disable Google Test install" FORCE)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(googletest)

    add_executable(TMAU_Lab2_tests
        test/LinearModelTests.cpp
        test/NonlinearModelTests.cpp
        test/DifferentialModelTests.cpp
        test/StabilityTests.cpp
        test/InputSignalTests.cpp
        test/SimulationTests.cpp
        test/InputTests.cpp
        test/ApplicationTests.cpp
    )
    target_link_libraries(TMAU_Lab2_tests PRIVATE tmau_core GTest::gtest_main GTest::gmock)
    include(GoogleTest)
    gtest_discover_tests(TMAU_Lab2_tests)

    # Run the real executable with scripted input so main.cpp is included in coverage.
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/src")
    configure_file(src/plot.py "${CMAKE_CURRENT_BINARY_DIR}/src/plot.py" COPYONLY)
    configure_file(test/application_smoke_input.txt
                   "${CMAKE_CURRENT_BINARY_DIR}/application_smoke_input.txt" COPYONLY)
    add_test(NAME ApplicationStartupSmoke
        COMMAND ${CMAKE_COMMAND}
            "-DAPP=$<TARGET_FILE:TMAU_Lab2>"
            "-DINPUT_FILE=${CMAKE_CURRENT_BINARY_DIR}/application_smoke_input.txt"
            "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/test/RunApplicationSmoke.cmake")
endif()
