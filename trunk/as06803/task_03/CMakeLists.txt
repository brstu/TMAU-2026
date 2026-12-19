cmake_minimum_required(VERSION 3.16)
project(Variant8_Task03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
option(ENABLE_COVERAGE "Enable coverage for GCC/Clang" OFF)

add_library(task03_core
    src/Model.cpp
    src/StabilityAnalyzer.cpp
    src/PIDController.cpp
    src/SetpointSchedule.cpp
    src/ToleranceMonitor.cpp
    src/Simulation.cpp
    src/ResponseMetrics.cpp
    src/PIDTuner.cpp
)
target_include_directories(task03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(task03_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
)

add_executable(pid_simulator src/main.cpp)
target_link_libraries(pid_simulator PRIVATE task03_core)
add_executable(pid_experiment src/PIDExperiment.cpp)
target_link_libraries(pid_experiment PRIVATE task03_core)

set_target_properties(pid_simulator pid_experiment PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${CONFIG}" CONFIG_UPPER)
    set_target_properties(pid_simulator pid_experiment PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}")
endforeach()

if(BUILD_TESTING)
    include(FetchContent)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
        FetchContent_MakeAvailable(googletest)
    endif()
    add_executable(task03_tests
        test/schedule_tests.cpp
        test/pid_tests.cpp
        test/simulation_tests.cpp
        test/stability_tests.cpp
        test/response_metrics_tests.cpp
        test/pid_tuner_tests.cpp)
    target_link_libraries(task03_tests PRIVATE task03_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(task03_tests)
endif()
