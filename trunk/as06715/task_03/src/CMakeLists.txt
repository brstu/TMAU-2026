add_library(variant21_task03_core STATIC
    model.cpp
    pid_controller.cpp
    simulator.cpp
    stability_analyzer.cpp
)

target_include_directories(variant21_task03_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_options(variant21_task03_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
)

add_executable(variant21_task03 main.cpp)
target_link_libraries(variant21_task03 PRIVATE variant21_task03_core)
target_compile_options(variant21_task03 PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
)

add_custom_command(TARGET variant21_task03 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/plot.py"
            "$<TARGET_FILE_DIR:variant21_task03>/plot.py"
    VERBATIM
)