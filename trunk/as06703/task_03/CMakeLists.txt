cmake_minimum_required(VERSION 3.16)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(Variant4_Task03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
option(BUILD_TESTING "Build unit tests" ON)

add_subdirectory(src)

if(BUILD_TESTING)
    include(FetchContent)
    find_package(GTest QUIET)

    if(NOT GTest_FOUND)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(Variant4_Task03_Tests
        test/pid_tests.cpp
        test/test_models.cpp
        test/test_simulation.cpp
    )

    target_include_directories(Variant4_Task03_Tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    target_link_libraries(Variant4_Task03_Tests PRIVATE
        variant4_core
        GTest::gtest_main
    )

    target_compile_options(Variant4_Task03_Tests PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
    )

    set_target_properties(Variant4_Task03_Tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test"
    )
    foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)
        string(TOUPPER "${CONFIG}" CONFIG_UPPER)
        set_target_properties(Variant4_Task03_Tests PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/test"
        )
    endforeach()

    include(GoogleTest)
    gtest_discover_tests(Variant4_Task03_Tests DISCOVERY_MODE PRE_TEST)
endif()