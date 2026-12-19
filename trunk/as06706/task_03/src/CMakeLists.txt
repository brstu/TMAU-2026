# Имена целей уникальны в пределах всего репозитория TMAU-2026:
# корневой CMakeLists.txt подключает src/ всех студентов в одну сборку.
add_library(as06706_task03_core STATIC
    PidController.cpp
    Simulation.cpp
    CsvLogger.cpp
)

target_include_directories(as06706_task03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(as06706_task03_core PUBLIC cxx_std_17)

add_executable(as06706_task03 main.cpp)
target_link_libraries(as06706_task03 PRIVATE as06706_task03_core)

if(MSVC)
    target_compile_options(as06706_task03_core PRIVATE /W4 /utf-8)
    target_compile_options(as06706_task03 PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06706_task03_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(as06706_task03 PRIVATE -Wall -Wextra -Wpedantic)
endif()
