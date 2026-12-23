include(FetchContent)
FetchContent_Declare(googletest URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
FetchContent_MakeAvailable(googletest)

add_executable(var8_tests test_pid.cpp)
target_link_libraries(var8_tests PRIVATE var8_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(var8_tests)