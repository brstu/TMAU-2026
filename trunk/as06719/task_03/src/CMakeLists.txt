cmake_minimum_required(VERSION 3.14)
project(as06719_task03 LANGUAGES CXX)

# Use the list-file directory, not the repository root or working directory.
set(task03_source "${CMAKE_CURRENT_LIST_DIR}")

# CMake target IDs are global in the course repository, so qualify them
# with the student and task IDs. Keep the existing executable filename.
add_library(as06719_task03_core STATIC
    "${task03_source}/Model1_9.cpp"
    "${task03_source}/Model2_3.cpp"
    "${task03_source}/Model3_7.cpp"
    "${task03_source}/PidController.cpp"
    "${task03_source}/PlantFactory.cpp"
    "${task03_source}/Simulation.cpp"
    "${task03_source}/CliOptions.cpp"
    "${task03_source}/Plot.cpp"
)
target_include_directories(as06719_task03_core PUBLIC "${task03_source}")
target_compile_features(as06719_task03_core PUBLIC cxx_std_17)
set_target_properties(as06719_task03_core PROPERTIES CXX_EXTENSIONS OFF)
target_compile_definitions(as06719_task03_core PRIVATE
    PLOT_SCRIPT="${task03_source}/plot.py")
if(MSVC)
    target_compile_options(as06719_task03_core PRIVATE /W4)
else()
    target_compile_options(as06719_task03_core PRIVATE -Wall -Wextra)
endif()

add_executable(as06719_task03_pid "${task03_source}/main.cpp")
target_link_libraries(as06719_task03_pid PRIVATE as06719_task03_core)
set_target_properties(as06719_task03_pid PROPERTIES
    OUTPUT_NAME PidControl
    CXX_EXTENSIONS OFF
)

# A standalone build includes the unit tests by default. In the shared
# course build keep dependency downloads opt-in; do not modify other tasks.
set(task03_tests_default OFF)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(task03_tests_default ON)
endif()
option(AS06719_TASK03_BUILD_TESTS "Build as06719 task 03 GoogleTest tests" ${task03_tests_default})

if(AS06719_TASK03_BUILD_TESTS)
    enable_testing()
    if(NOT TARGET GTest::gtest_main)
        find_package(GTest QUIET)
    endif()
    if(NOT TARGET GTest::gtest_main AND NOT TARGET GTest::Main)
        include(FetchContent)
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
    if(TARGET GTest::gtest_main)
        set(task03_gtest_main GTest::gtest_main)
    else()
        set(task03_gtest_main GTest::Main)
    endif()
    add_executable(as06719_task03_tests
        "${task03_source}/../test/test_pid.cpp"
        "${task03_source}/../test/test_plants.cpp"
        "${task03_source}/../test/test_simulation.cpp"
        "${task03_source}/../test/test_cli.cpp"
    )
    target_link_libraries(as06719_task03_tests PRIVATE
        as06719_task03_core ${task03_gtest_main})
    set_target_properties(as06719_task03_tests PROPERTIES
        OUTPUT_NAME pid_tests
        CXX_EXTENSIONS OFF)
    include(GoogleTest)
    gtest_discover_tests(as06719_task03_tests)
endif()
