add_library(as06802_task03_core STATIC
    thermal_objects.cpp
    recurrent_pid.cpp
    control_loop.cpp
)
target_include_directories(as06802_task03_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(as06802_task03_app main.cpp)
set_target_properties(as06802_task03_app PROPERTIES OUTPUT_NAME task03)
target_link_libraries(as06802_task03_app PRIVATE as06802_task03_core)
