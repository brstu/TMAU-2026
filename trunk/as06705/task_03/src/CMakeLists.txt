# This file also allows the course repository's CI to add this directory
# directly with add_subdirectory(.../task_03/src).

add_library(pid_core
    Models.cpp
    PIDController.cpp
    Simulation.cpp
)
target_include_directories(pid_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(pid_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(pid_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(task_03 main.cpp)
target_link_libraries(task_03 PRIVATE pid_core)

# Keep the executable at a predictable path for run_all.bat, regardless
# of the selected Visual Studio configuration (Debug/Release).
set_target_properties(task_03 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}"
)
