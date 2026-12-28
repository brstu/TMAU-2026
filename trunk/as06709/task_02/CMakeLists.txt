cmake_minimum_required(VERSION 3.20)
project(task_02_variant17 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_library(model_lib
    src/Model.cpp
    src/LinearModel17.cpp
    src/NonlinearModel21.cpp
    src/DifferentialModel35.cpp
    src/StabilityAnalyzer.cpp
    src/InputSignal.cpp
)
target_include_directories(model_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(task_02 src/main.cpp)
target_link_libraries(task_02 PRIVATE model_lib)

enable_testing()
add_executable(task_02_tests
    test/ModelTests.cpp
    test/StabilityAnalyzerTests.cpp
    test/SimulationStepParameterizedTests.cpp
    test/InputSignalTests.cpp
)
target_link_libraries(task_02_tests PRIVATE model_lib GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(task_02_tests)

if(MSVC)
    target_compile_options(model_lib PRIVATE /W4 /utf-8 /Zi /Od)
    target_compile_options(task_02 PRIVATE /W4 /utf-8 /Zi /Od)
    target_compile_options(task_02_tests PRIVATE /W4 /utf-8 /Zi /Od)
    target_link_options(task_02 PRIVATE /DEBUG)
    target_link_options(task_02_tests PRIVATE /DEBUG)
else()
    target_compile_options(model_lib PRIVATE -Wall -Wextra -pedantic)
    target_compile_options(task_02 PRIVATE -Wall -Wextra -pedantic)
    target_compile_options(task_02_tests PRIVATE -Wall -Wextra -pedantic)
endif()
