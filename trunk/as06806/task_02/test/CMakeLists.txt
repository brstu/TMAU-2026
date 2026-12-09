cmake_minimum_required(VERSION 3.15)

set(TMAU_GTEST_VENDORED_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/googletest)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK ON CACHE BOOL "" FORCE)

if(NOT TARGET gtest)
    if(EXISTS ${TMAU_GTEST_VENDORED_DIR}/CMakeLists.txt)
        message(STATUS "Google Test: локальная копия ${TMAU_GTEST_VENDORED_DIR}")
        add_subdirectory(${TMAU_GTEST_VENDORED_DIR} ${CMAKE_BINARY_DIR}/googletest EXCLUDE_FROM_ALL)
    else()
        message(STATUS "Google Test: загрузка через FetchContent (v1.14.0)")
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        )
        FetchContent_MakeAvailable(googletest)
    endif()
endif()

include(GoogleTest)

add_executable(as06806_task_02_tests
    test_main.cpp
    ConsoleAppTest.cpp
    LinearModel11Test.cpp
    LinearModel19Test.cpp
    NonlinearModel21Test.cpp
    NonlinearModel22Test.cpp
    NonlinearModel23Test.cpp
    ODEModel33Test.cpp
    PolynomialRootsTest.cpp
    SignalGeneratorTest.cpp
    SimulatorTest.cpp
    StabilityAnalyzerTest.cpp
    MockModelTest.cpp
)

set_target_properties(as06806_task_02_tests PROPERTIES OUTPUT_NAME task_02_tests)

target_link_libraries(as06806_task_02_tests PRIVATE as06806_models gtest gmock)

if(MSVC)
    target_compile_options(as06806_task_02_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06806_task_02_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TMAU_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(as06806_task_02_tests PRIVATE --coverage -O0 -g)
    target_link_options(as06806_task_02_tests PRIVATE --coverage)
endif()

gtest_discover_tests(as06806_task_02_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    DISCOVERY_TIMEOUT 60
)
