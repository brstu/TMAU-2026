add_executable(as06819_task03_tests
    test_plants.cpp
    test_pid_and_loop.cpp
)
target_link_libraries(as06819_task03_tests PRIVATE as06819_task03_core GTest::gtest_main)
if(MSVC)
    target_compile_options(as06819_task03_tests PRIVATE /utf-8)
endif()

include(GoogleTest)
gtest_discover_tests(as06819_task03_tests DISCOVERY_MODE PRE_TEST NO_PRETTY_VALUES)
