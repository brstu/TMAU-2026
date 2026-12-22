add_library(variant4_core STATIC
    models.cpp
    pid.cpp
    simulation.cpp
)

target_include_directories(variant4_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_options(variant4_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
)

add_executable(pid_simulator main.cpp)
target_link_libraries(pid_simulator PRIVATE variant4_core)

target_compile_definitions(pid_simulator PRIVATE
    PLOT_SCRIPT_SOURCE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/plot.py"
)

target_compile_options(pid_simulator PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
)

set_target_properties(pid_simulator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${CONFIG}" CONFIG_UPPER)
    set_target_properties(pid_simulator PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}"
    )
endforeach()