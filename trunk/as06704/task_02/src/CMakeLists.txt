
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(timay_core_task_02
    model.cpp
    stability_analyzer.cpp
    input_signal.cpp
    simulator.cpp
    csv_writer.cpp
)

target_include_directories(timay_core_task_02 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(MSVC)
    target_compile_options(timay_core_task_02 PRIVATE /W4)
else()
    target_compile_options(timay_core_task_02 PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(TiMAY_task_02
    main.cpp
)

target_link_libraries(TiMAY_task_02 PRIVATE
    timay_core_task_02
)

set_target_properties(TiMAY_task_02 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
