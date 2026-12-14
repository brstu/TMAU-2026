cmake_minimum_required(VERSION 3.15)
set(CMAKE_POLICY_VERSION_MINIMUM 3.15)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(TiMAY_Variant12_Task03 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

include(CTest)
add_subdirectory(src)

if(BUILD_TESTING)
    include(FetchContent)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        # Эта строчка спасает от ошибки внутри самого Google Test
        set(CMAKE_POLICY_VERSION_MINIMUM 3.5) 
        
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip)
        FetchContent_MakeAvailable(googletest)
    endif()
    
    add_executable(TiMAY_PID_Tests test/pid_tests.cpp)
    target_link_libraries(TiMAY_PID_Tests PRIVATE pid_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(TiMAY_PID_Tests)
endif()
