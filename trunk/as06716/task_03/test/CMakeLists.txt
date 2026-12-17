include(FetchContent)

FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
    GIT_SHALLOW TRUE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(task03_as06716_tests test_models.cpp test_pid.cpp test_simulation.cpp test_results.cpp test_console.cpp test_app.cpp)
target_link_libraries(task03_as06716_tests PRIVATE task03_as06716_core GTest::gtest_main GTest::gmock)

include(GoogleTest)
gtest_discover_tests(task03_as06716_tests DISCOVERY_MODE PRE_TEST)
