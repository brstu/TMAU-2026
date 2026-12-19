add_library(variant4_core STATIC
    models.cpp
    StabilityAnalyzer.cpp
)

target_include_directories(variant4_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(variant4_core PUBLIC
    PLOT_SCRIPT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/plot.py"
)

target_compile_options(variant4_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
)

# Нужно, чтобы gcovr видел покрытие библиотеки (как для тестов)
if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(variant4_core PUBLIC --coverage -O0 -g)
    target_link_options(variant4_core PUBLIC --coverage)
endif()

add_executable(variant4 main.cpp)
target_link_libraries(variant4 PRIVATE variant4_core)
target_compile_options(variant4 PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
)