cmake_minimum_required(VERSION 3.21)
project(as06804_task03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

option(TASK03_BUILD_TESTS "Build Google Test based unit tests" ON)
option(TASK03_ENABLE_COVERAGE "Instrument the core library with gcov" ON)

add_subdirectory(src)

if(BUILD_TESTING AND TASK03_BUILD_TESTS)
    include(FetchContent)

    # Offline mode: point GTEST_SOURCE_DIR at a local googletest checkout.
    if(DEFINED ENV{GTEST_SOURCE_DIR} AND EXISTS "$ENV{GTEST_SOURCE_DIR}/CMakeLists.txt")
        set(FETCHCONTENT_SOURCE_DIR_GOOGLETEST "$ENV{GTEST_SOURCE_DIR}" CACHE PATH "" FORCE)
    endif()

    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(test)
endif()
