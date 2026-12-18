# Имена целей уникальны в пределах всего репозитория TMAU-2026:
# корневой CMakeLists.txt подключает src/ всех студентов в одну сборку.
add_library(as06706_task02_core STATIC
    StabilityAnalyzer.cpp
    Simulator.cpp
    ResultWriter.cpp
)

target_include_directories(as06706_task02_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(as06706_task02_core PUBLIC cxx_std_17)

add_executable(as06706_task02 main.cpp)
target_link_libraries(as06706_task02 PRIVATE as06706_task02_core)

if(MSVC)
    target_compile_options(as06706_task02_core PRIVATE /W4 /utf-8)
    target_compile_options(as06706_task02 PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06706_task02_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(as06706_task02 PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(TMAU_ENABLE_COVERAGE AND NOT MSVC)
    target_compile_options(as06706_task02_core PUBLIC --coverage -O0 -g)
    target_link_options(as06706_task02_core PUBLIC --coverage)
    target_compile_options(as06706_task02 PRIVATE --coverage -O0 -g)
    target_link_options(as06706_task02 PRIVATE --coverage)
endif()
