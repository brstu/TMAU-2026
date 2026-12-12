# CMake configuration for the course repository, which adds this src
# directory directly with add_subdirectory().

add_library(as06705_task_03_pid_core
    Models.cpp
    PIDController.cpp
    Simulation.cpp
)

target_include_directories(as06705_task_03_pid_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_compile_features(as06705_task_03_pid_core PUBLIC cxx_std_17)

add_executable(as06705_task_03
    main.cpp
)
target_link_libraries(as06705_task_03 PRIVATE as06705_task_03_pid_core)

if(MSVC)
    target_compile_options(as06705_task_03_pid_core PRIVATE /W4 /utf-8)
    target_compile_options(as06705_task_03 PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06705_task_03_pid_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(as06705_task_03 PRIVATE -Wall -Wextra -Wpedantic)
endif()
