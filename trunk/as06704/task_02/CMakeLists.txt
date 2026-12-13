
cmake_minimum_required(VERSION 3.16)

project(TiMAY_Variant12_Task02 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

option(ENABLE_COVERAGE "Enable code coverage" OFF)

set(TIMAY_TASK02_SOURCES
    src/model.cpp
    src/stability_analyzer.cpp
    src/input_signal.cpp
    src/simulator.cpp
    src/csv_writer.cpp
)

add_library(timay_core_task_02 STATIC
    ${TIMAY_TASK02_SOURCES}
)

target_include_directories(timay_core_task_02 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_options(timay_core_task_02 PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(timay_core_task_02 PRIVATE --coverage -O0 -g)
    target_link_options(timay_core_task_02 INTERFACE --coverage)
endif()

add_executable(TiMAY_task_02 src/main.cpp)

target_link_libraries(TiMAY_task_02 PRIVATE
    timay_core_task_02
)

set_target_properties(TiMAY_task_02 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${CONFIG}" CONFIG_UPPER)
    set_target_properties(TiMAY_task_02 PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin"
    )
endforeach()

if(BUILD_TESTING)
    include(FetchContent)

    find_package(GTest QUIET)

    if(NOT GTest_FOUND)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

       	FetchContent_Declare(
    		googletest
    		URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    		DOWNLOAD_EXTRACT_TIMESTAMP TRUE
	)

        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(TiMAY_Tests
        test/model_tests.cpp
        test/stability_tests.cpp
        test/input_signal_tests.cpp
        test/simulator_tests.cpp
        test/euler_convergence_tests.cpp
        test/csv_writer_tests.cpp
    )

    target_link_libraries(TiMAY_Tests PRIVATE
        timay_core_task_02
        GTest::gtest_main
    )

    target_compile_options(TiMAY_Tests PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
    )

    if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(TiMAY_Tests PRIVATE --coverage -O0 -g)
        target_link_options(TiMAY_Tests PRIVATE --coverage)
    endif()

    set_target_properties(TiMAY_Tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test"
    )

    foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)
        string(TOUPPER "${CONFIG}" CONFIG_UPPER)
        set_target_properties(TiMAY_Tests PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/test"
        )
    endforeach()

    include(GoogleTest)

    gtest_discover_tests(
        TiMAY_Tests
        DISCOVERY_MODE PRE_TEST
    )
endif()
