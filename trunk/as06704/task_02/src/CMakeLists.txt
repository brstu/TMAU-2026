set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(timay_task02_core
    model.cpp
    stability_analyzer.cpp
    input_signal.cpp
    simulator.cpp
    csv_writer.cpp
)

target_include_directories(timay_task02_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(MSVC)
    target_compile_options(timay_task02_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(timay_task02_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(TiMAY_task02
    main.cpp
)

target_link_libraries(TiMAY_task02 PRIVATE timay_task02_core)

set_target_properties(TiMAY_task02 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
