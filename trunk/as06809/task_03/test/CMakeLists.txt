add_executable(as06809_task03_tests
    test_dynamic_plants.cpp
    test_pid_feedback.cpp
)
target_link_libraries(as06809_task03_tests PRIVATE as06809_task03_core GTest::gtest_main)
if(MSVC)
    target_compile_options(as06809_task03_tests PRIVATE /utf-8)
endif()

include(GoogleTest)
gtest_discover_tests(as06809_task03_tests DISCOVERY_MODE PRE_TEST NO_PRETTY_VALUES)
