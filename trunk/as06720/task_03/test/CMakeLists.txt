include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Анализатор устойчивости из ПР №2 используется для сверки
# критического коэффициента Ku с корнями характеристического уравнения
set(TASK2 ${CMAKE_CURRENT_SOURCE_DIR}/../../task_02/src)

add_executable(task3_as06720_tests
    test_pid.cpp
    test_closed_loop.cpp
    test_ziegler_nichols.cpp
    test_writer.cpp
    ${TASK2}/StabilityAnalyzer.cpp
)
target_include_directories(task3_as06720_tests PRIVATE ${TASK2})
target_link_libraries(task3_as06720_tests PRIVATE as06720_pid GTest::gmock_main)
set_target_properties(task3_as06720_tests PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)

include(GoogleTest)
gtest_discover_tests(task3_as06720_tests)
