add_library(as06808_task03_core STATIC
    CsvLogger.cpp
    PidController.cpp
    Plants.cpp
    Simulation.cpp
)

target_include_directories(as06808_task03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(as06808_task03_core PUBLIC cxx_std_17)

add_executable(as06808_task03_app main.cpp)
target_link_libraries(as06808_task03_app PRIVATE as06808_task03_core)
