add_executable(as06812_tests
    TestModel_1_2.cpp
    TestModel_2_4.cpp
    TestModel_3_6.cpp
    TestSimulator.cpp
    TestStability.cpp
    TestSignals.cpp
)

target_link_libraries(as06812_tests PRIVATE
    as06812_models
    GTest::gtest_main
    GTest::gmock_main
)

if(MSVC)
    target_compile_options(as06812_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06812_tests PRIVATE -Wall -Wextra)
endif()

if(TMAU_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(as06812_tests PRIVATE --coverage -O0 -g)
    target_link_options(as06812_tests PRIVATE --coverage)
endif()

include(GoogleTest)
gtest_discover_tests(as06812_tests DISCOVERY_MODE PRE_TEST NO_PRETTY_VALUES)