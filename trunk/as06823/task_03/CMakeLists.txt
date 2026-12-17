cmake_minimum_required(VERSION 3.16)

project(TMAU_Task_03 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

include(CTest)

add_subdirectory(src)

if(BUILD_TESTING)

    include(FetchContent)

    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )

    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(googletest)

    add_executable(as06823_task_03_tests
        test/test_pid.cpp
        test/test_plants.cpp
        test/test_simulation.cpp
        test/test_exporter.cpp
    )

    target_link_libraries(as06823_task_03_tests PRIVATE
        as06823_task_03_core
        GTest::gtest_main
    )

    target_compile_features(as06823_task_03_tests PRIVATE cxx_std_17)

    if(MSVC)
        target_compile_options(as06823_task_03_tests PRIVATE /W4)
    else()
        target_compile_options(as06823_task_03_tests PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()

    add_test(
        NAME as06823_task_03_tests
        COMMAND as06823_task_03_tests
    )

endif()