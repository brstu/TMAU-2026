cmake_minimum_required(VERSION 3.16)

set(TMAU_GTEST_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/googletest)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK ON CACHE BOOL "" FORCE)

if(EXISTS ${TMAU_GTEST_DIR}/CMakeLists.txt)
    message(STATUS "Google Test: локальная копия ${TMAU_GTEST_DIR}")
    add_subdirectory(${TMAU_GTEST_DIR} ${CMAKE_BINARY_DIR}/googletest EXCLUDE_FROM_ALL)
else()
    message(STATUS "Google Test: загрузка через FetchContent (v1.17.0)")
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(googletest)
endif()

include(GoogleTest)

add_executable(task03_tests
    PidTests.cpp
    PlantTests.cpp
    SimulationTests.cpp
    CsvTests.cpp
)

target_link_libraries(task03_tests PRIVATE as06722_task03_core gtest gtest_main gmock)

if(MSVC)
    target_compile_options(task03_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(task03_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

gtest_add_tests(TARGET task03_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    TEST_PREFIX "gtest:"
)
