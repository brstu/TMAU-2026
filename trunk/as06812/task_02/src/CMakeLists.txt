add_library(as06812_models STATIC
    Model_1_2.cpp
    Model_2_4.cpp
    Model_3_6.cpp
    InputSignal.cpp
    StabilityAnalyzer.cpp
    Simulator.cpp
)

target_include_directories(as06812_models PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(as06812_task_02 main.cpp)
target_link_libraries(as06812_task_02 PRIVATE as06812_models)

if(MSVC)
    target_compile_options(as06812_models PRIVATE /W4 /utf-8)
    target_compile_options(as06812_task_02 PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06812_models PRIVATE -Wall -Wextra)
    target_compile_options(as06812_task_02 PRIVATE -Wall -Wextra)
endif()

if(TMAU_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(as06812_models PUBLIC --coverage -O0 -g)
    target_link_options(as06812_models PUBLIC --coverage)
    target_compile_options(as06812_task_02 PRIVATE --coverage -O0 -g)
    target_link_options(as06812_task_02 PRIVATE --coverage)
endif()