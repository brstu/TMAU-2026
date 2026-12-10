add_executable(as06808_task02_tests
    test_csv.cpp
    test_models.cpp
    test_signals.cpp
    test_simulator.cpp
    test_stability.cpp
)

target_link_libraries(as06808_task02_tests
    PRIVATE
        as06808_task02_core
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(as06808_task02_tests)
