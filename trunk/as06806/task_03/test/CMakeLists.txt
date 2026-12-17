cmake_minimum_required(VERSION 3.15)

set(TMAU_GTEST_VENDORED_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/googletest)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK ON CACHE BOOL "" FORCE)

if(NOT TARGET gtest)
    if(EXISTS ${TMAU_GTEST_VENDORED_DIR}/CMakeLists.txt)
        message(STATUS "Google Test: local copy ${TMAU_GTEST_VENDORED_DIR}")
        add_subdirectory(${TMAU_GTEST_VENDORED_DIR} ${CMAKE_BINARY_DIR}/googletest EXCLUDE_FROM_ALL)
    else()
        message(STATUS "Google Test: FetchContent v1.14.0")
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        )
        FetchContent_MakeAvailable(googletest)
    endif()
endif()

include(GoogleTest)

add_executable(as06806_task_03_tests
    test_main.cpp
    PlantModelsTest.cpp
    PidControllerTest.cpp
    ClosedLoopSimulatorTest.cpp
    ConsoleAppTest.cpp
)

set_target_properties(as06806_task_03_tests PROPERTIES OUTPUT_NAME task_03_tests)

target_link_libraries(as06806_task_03_tests PRIVATE as06806_task03_lib gtest gmock)

if(MSVC)
    target_compile_options(as06806_task_03_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06806_task_03_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TMAU_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(as06806_task_03_tests PRIVATE --coverage -O0 -g)
    target_link_options(as06806_task_03_tests PRIVATE --coverage)
endif()

gtest_discover_tests(as06806_task_03_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    DISCOVERY_TIMEOUT 60
)
