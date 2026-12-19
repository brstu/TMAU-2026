add_library(as06819_task03_core STATIC
    plant_models.cpp
    pid_regulator.cpp
    loop_simulator.cpp
)
target_include_directories(as06819_task03_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(as06819_task03_app main.cpp)
set_target_properties(as06819_task03_app PROPERTIES OUTPUT_NAME task03)
target_link_libraries(as06819_task03_app PRIVATE as06819_task03_core)
