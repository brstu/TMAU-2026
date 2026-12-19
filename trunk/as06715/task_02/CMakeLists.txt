cmake_minimum_required(VERSION 3.16)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(Variant21_Task02 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
option(ENABLE_COVERAGE "Enable coverage instrumentation" ON)

if(BUILD_TESTING)
    include(FetchContent)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        )
        FetchContent_MakeAvailable(googletest)
    endif()
endif()

# ================= Ядро =================
add_library(variant21_core STATIC
    src/model.cpp
    src/input_signal.cpp
    src/simulator.cpp
    src/stability_analyzer.cpp
)
target_include_directories(variant21_core PUBLIC src)

target_compile_options(variant21_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8;/W4;/Zi>
)

if(MSVC)
    target_link_options(variant21_core INTERFACE /DEBUG)
endif()
if(MINGW)
    target_compile_options(variant21_core PRIVATE -gcodeview -O0)
    target_link_options(variant21_core INTERFACE -gcodeview)
endif()
if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MINGW)
    target_compile_options(variant21_core PRIVATE --coverage -O0 -g)
    target_link_options(variant21_core INTERFACE --coverage)
endif()

# ================= Симулятор =================
add_executable(variant21 src/main.cpp)
target_link_libraries(variant21 PRIVATE variant21_core)

set_property(TARGET variant21 PROPERTY
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_custom_command(TARGET variant21 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/src/plot.py"
            "$<TARGET_FILE_DIR:variant21>/plot.py"
    VERBATIM
)

# ================= Тесты =================
if(BUILD_TESTING)
    add_executable(variant21_tests
        test/model_tests.cpp
        test/input_signal_tests.cpp
        test/simulator_tests.cpp
        test/stability_tests.cpp
        test/mock_signal_tests.cpp
    )

    target_link_libraries(variant21_tests PRIVATE
        variant21_core
        GTest::gmock_main
    )

    # MSVC не определяет M_PI в <cmath> без этой макро-константы
    target_compile_definitions(variant21_tests PRIVATE _USE_MATH_DEFINES)

    target_compile_options(variant21_tests PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/utf-8;/W4;/Zi>
    )

    if(MSVC)
        target_link_options(variant21_tests PRIVATE /DEBUG)
    endif()
    if(MINGW)
        target_compile_options(variant21_tests PRIVATE -gcodeview -O0)
        target_link_options(variant21_tests PRIVATE -gcodeview)
    endif()
    if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MINGW)
        target_compile_options(variant21_tests PRIVATE --coverage -O0 -g)
        target_link_options(variant21_tests PRIVATE --coverage)
    endif()

    set_target_properties(variant21_tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test"
    )
    foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)
        string(TOUPPER "${CONFIG}" CONFIG_UPPER)
        set_target_properties(variant21_tests PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/test"
        )
    endforeach()

    include(GoogleTest)
    gtest_discover_tests(variant21_tests DISCOVERY_MODE PRE_TEST)
endif()