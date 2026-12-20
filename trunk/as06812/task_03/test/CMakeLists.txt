add_executable(as06812_task03_tests Tests.cpp)

target_link_libraries(as06812_task03_tests PRIVATE
    as06812_task03_core
    GTest::gtest_main
)

if(MSVC)
    target_compile_options(as06812_task03_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06812_task03_tests PRIVATE -Wall -Wextra)
endif()

if(TMAU_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(as06812_task03_tests PRIVATE --coverage -O0 -g)
    target_link_options(as06812_task03_tests PRIVATE --coverage)
endif()

include(GoogleTest)
gtest_discover_tests(as06812_task03_tests DISCOVERY_MODE PRE_TEST NO_PRETTY_VALUES)