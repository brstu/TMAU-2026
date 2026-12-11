add_executable(task03_tests
    test_models.cpp
    test_pid.cpp
    test_engine.cpp
    test_exporter.cpp
)
target_link_libraries(task03_tests PRIVATE task03_core GTest::gmock_main)
include(GoogleTest)
gtest_discover_tests(task03_tests)