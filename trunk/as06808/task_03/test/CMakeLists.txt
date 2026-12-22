add_executable(as06808_task03_tests
    test_csv.cpp
    test_pid.cpp
    test_plants.cpp
    test_simulation.cpp
)

target_link_libraries(as06808_task03_tests
    PRIVATE
        as06808_task03_core
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(as06808_task03_tests DISCOVERY_TIMEOUT 30)
