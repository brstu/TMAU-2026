cmake_minimum_required(VERSION 3.14)
project(PidControl LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Библиотека с логикой (объекты, ПИД, симулятор, разбор аргументов) ---
add_library(pid_core STATIC
    src/Model1_9.cpp
    src/Model2_3.cpp
    src/Model3_7.cpp
    src/PidController.cpp
    src/PlantFactory.cpp
    src/Simulation.cpp
    src/CliOptions.cpp
    src/Plot.cpp
)
target_include_directories(pid_core PUBLIC src)
# Путь к скрипту графиков: программа сама открывает график после запуска
target_compile_definitions(pid_core PRIVATE
    PLOT_SCRIPT="${CMAKE_CURRENT_SOURCE_DIR}/src/plot.py")
if(MSVC)
    target_compile_options(pid_core PRIVATE /W4)
else()
    target_compile_options(pid_core PRIVATE -Wall -Wextra)
endif()

# --- Исполняемый файл ---
add_executable(PidControl src/main.cpp)
target_link_libraries(PidControl PRIVATE pid_core)

# --- Модульные тесты (Google Test) ---
enable_testing()

# Сначала ищем установленный GoogleTest, иначе скачиваем при конфигурации
find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(pid_tests
    test/test_pid.cpp
    test/test_plants.cpp
    test/test_simulation.cpp
    test/test_cli.cpp
)
target_link_libraries(pid_tests PRIVATE pid_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(pid_tests)
