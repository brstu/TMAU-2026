add_library(variant21_core STATIC
    model.cpp
    input_signal.cpp
    simulator.cpp
    stability_analyzer.cpp
)

target_include_directories(variant21_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(variant21_core PUBLIC
    PLOT_SCRIPT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/plot.py"
)

target_compile_options(variant21_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
)

add_executable(variant21 main.cpp)
target_link_libraries(variant21 PRIVATE variant21_core)
target_compile_options(variant21 PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
)

add_custom_command(TARGET variant21 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/plot.py"
            "$<TARGET_FILE_DIR:variant21>/plot.py"
    VERBATIM
)