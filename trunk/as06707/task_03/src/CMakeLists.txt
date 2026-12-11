add_library(task03_core STATIC
    Model1_1.cpp
    Model2_5.cpp
    Model3_9.cpp
    PIDController.cpp
    SimulationEngine.cpp
    CSVExporter.cpp
)
target_include_directories(task03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(task03_app main.cpp)
target_link_libraries(task03_app PRIVATE task03_core)