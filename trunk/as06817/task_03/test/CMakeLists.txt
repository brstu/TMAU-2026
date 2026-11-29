add_executable(as06817_task03_tests
    test_control_system.cpp
    test_csv_writer.cpp
    test_models.cpp
    test_pid.cpp
)

target_include_directories(as06817_task03_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(as06817_task03_tests
    PRIVATE
        as06817_task03_core
        GTest::gmock_main
)

include(GoogleTest)
gtest_discover_tests(as06817_task03_tests DISCOVERY_TIMEOUT 30)
