
add_library(model_core_task_02
    Model.cpp
    StabilityAnalyzer.cpp
    Simulation.cpp
)

target_include_directories(model_core_task_02 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_options(model_core_task_02 PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>
)

if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(model_core_task_02 PRIVATE --coverage -O0 -g)
    target_link_options(model_core_task_02 INTERFACE --coverage)
endif()

add_executable(model_simulator_task_02 main.cpp)
target_link_libraries(model_simulator_task_02 PRIVATE model_core_task_02)

file(TO_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/plot.py" PLOT_SCRIPT_SOURCE_PATH)

target_compile_definitions(model_simulator_task_02 PRIVATE
    PLOT_SCRIPT_SOURCE_PATH="${PLOT_SCRIPT_SOURCE_PATH}"
)

set_target_properties(model_simulator_task_02 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${CONFIG}" CONFIG_UPPER)
    set_target_properties(model_simulator_task_02 PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin"
    )
endforeach()

add_custom_command(TARGET model_simulator_task_02 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/plot.py"
            "$<TARGET_FILE_DIR:model_simulator_task_02>/plot.py"
    VERBATIM
)
