add_library(as06809_task03_core STATIC
    dynamic_plants.cpp
    discrete_pid.cpp
    feedback_loop.cpp
)
target_include_directories(as06809_task03_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(as06809_task03_app main.cpp)
set_target_properties(as06809_task03_app PROPERTIES OUTPUT_NAME task03)
target_link_libraries(as06809_task03_app PRIVATE as06809_task03_core)
