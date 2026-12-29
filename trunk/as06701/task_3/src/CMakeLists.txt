cmake_minimum_required(VERSION 3.14)

# Файл рассчитан на два сценария использования:
#   1. GitHub CI:  cmake -S src -B build   (src здесь — корень проекта)
#   2. Локально:   cmake -S .   -B build   (через add_subdirectory(src) из root)
# Все пути считаются от CMAKE_CURRENT_SOURCE_DIR, поэтому оба режима
# работают без правок и без хардкода абсолютных путей.

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(DiscreteSim CXX)
endif()

if(CMAKE_VERSION VERSION_GREATER_EQUAL "4.0")
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

option(ENABLE_COVERAGE "Enable coverage" OFF)
if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

# --- Пути, не зависящие от того, кто вызвал cmake ---
set(SIM_SRC_DIR  "${CMAKE_CURRENT_SOURCE_DIR}")
set(SIM_TEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../test")

# --- Библиотека ядра ---
add_library(simcore STATIC "${SIM_SRC_DIR}/stability_analyzer.cpp")
target_include_directories(simcore PUBLIC "${SIM_SRC_DIR}")

# --- Приложение ---
add_executable(aaaaa "${SIM_SRC_DIR}/main.cpp")
target_link_libraries(aaaaa PRIVATE simcore)

# --- Тесты ---
# Собираем список только из реально существующих файлов: CI не должен
# падать, если какой-то опциональный test_*.cpp ещё не закоммичен.
set(SIM_TEST_SOURCES "")
foreach(test_name IN ITEMS test_models test_stability test_inputs test_pid)
    set(test_path "${SIM_TEST_DIR}/${test_name}.cpp")
    if(EXISTS "${test_path}")
        list(APPEND SIM_TEST_SOURCES "${test_path}")
    else()
        message(WARNING "Test source not found, skipping: ${test_path}")
    endif()
endforeach()

if(SIM_TEST_SOURCES)
    enable_testing()

    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(sim_tests ${SIM_TEST_SOURCES})
    target_link_libraries(sim_tests PRIVATE
        simcore
        GTest::gtest_main
        GTest::gmock
    )
    target_include_directories(sim_tests PRIVATE
        "${SIM_SRC_DIR}"
        "${SIM_TEST_DIR}"
    )

    include(GoogleTest)
    gtest_discover_tests(sim_tests)
endif()
