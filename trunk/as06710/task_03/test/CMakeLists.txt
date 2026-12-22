include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set(LAB1 ${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src)

add_executable(task3_as06710_tests
    test_pid.cpp
    test_simulation.cpp
    ../src/PID.cpp
    ../src/Simulation.cpp
    ${LAB1}/Model_1_1.cpp
    ${LAB1}/Model_2_3.cpp
    ${LAB1}/Model_3_5.cpp
    ${LAB1}/Signal.cpp
)
target_include_directories(task3_as06710_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../src
    ${LAB1}
)
target_link_libraries(task3_as06710_tests PRIVATE GTest::gtest_main)
if(MSVC)
    target_compile_options(task3_as06710_tests PRIVATE /utf-8)
endif()

include(GoogleTest)
gtest_discover_tests(task3_as06710_tests)