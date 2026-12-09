add_library(as06812_task03_core STATIC
    PlantModels.cpp
    PidRegulator.cpp
    LoopSimulator.cpp
)

target_include_directories(as06812_task03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(as06812_task_03 main.cpp)
target_link_libraries(as06812_task_03 PRIVATE as06812_task03_core)

if(MSVC)
    target_compile_options(as06812_task03_core PRIVATE /W4 /utf-8)
    target_compile_options(as06812_task_03 PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06812_task03_core PRIVATE -Wall -Wextra)
    target_compile_options(as06812_task_03 PRIVATE -Wall -Wextra)
endif()

if(TMAU_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(as06812_task03_core PUBLIC --coverage -O0 -g)
    target_link_options(as06812_task03_core PUBLIC --coverage)
    target_compile_options(as06812_task_03 PRIVATE --coverage -O0 -g)
    target_link_options(as06812_task_03 PRIVATE --coverage)
endif()