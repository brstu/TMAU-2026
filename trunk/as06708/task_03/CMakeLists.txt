cmake_minimum_required(VERSION 3.16)
project(tmau_lr3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# The plant models are reused from laboratory work No. 1 without modification.
set(MODELS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../task_01/src")
if(NOT EXISTS "${MODELS_DIR}/model_realizations.cpp")
    message(FATAL_ERROR "Не найден исходный код моделей ЛР №1: ${MODELS_DIR}")
endif()

# The source directory can also be configured directly by the repository root
# CMakeLists.txt (it globs trunk/as0*/*/src/).
add_subdirectory(src)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(tmau_lr3_tests
    test/pid_controller_tests.cpp
    test/plant_factory_tests.cpp
    test/simulation_tests.cpp
)
target_link_libraries(tmau_lr3_tests PRIVATE TmauPid GTest::gtest_main)
target_compile_definitions(tmau_lr3_tests PRIVATE
    TMAU_TEST_RESULTS_DIR="${CMAKE_CURRENT_BINARY_DIR}/test_results"
)

include(GoogleTest)
gtest_discover_tests(tmau_lr3_tests)

message(STATUS "TMAU LR3: models from ${MODELS_DIR}")
message(STATUS "TMAU LR3: tests enabled (Google Test)")
