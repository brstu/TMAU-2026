add_executable(task03_tests
    test_pid.cpp
    test_models.cpp
    test_simulation.cpp
)

target_link_libraries(task03_tests PRIVATE
    task03_core
    GTest::gtest_main
    GTest::gmock
)

foreach(target task03_tests)
    if(MSVC)
        target_compile_options(${target} PRIVATE /utf-8 /W4)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

include(GoogleTest)
gtest_discover_tests(task03_tests
    DISCOVERY_MODE PRE_TEST
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
)
