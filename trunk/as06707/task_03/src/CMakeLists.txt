add_library(task03_core STATIC
    Model1_1.cpp
    Model2_5.cpp
    Model3_9.cpp
    PIDController.cpp
    SimulationEngine.cpp
    CSVExporter.cpp
)

target_include_directories(task03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(task03_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(task03_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(task_03 main.cpp)
target_link_libraries(task_03 PRIVATE task03_core)

set_target_properties(task_03 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}"
)