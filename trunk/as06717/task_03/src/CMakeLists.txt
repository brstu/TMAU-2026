add_library(var8_core STATIC dynamic_plants.cpp discrete_pid.cpp feedback_loop.cpp)
target_include_directories(var8_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(task3_app main.cpp)
target_link_libraries(task3_app PRIVATE var8_core)
set_target_properties(task3_app PROPERTIES OUTPUT_NAME task3)