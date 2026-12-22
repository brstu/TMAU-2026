add_library(as06817_task03_core STATIC
    control_system.cpp
    csv_writer.cpp
    diff_model.cpp
    linear_model.cpp
    nonlinear_model.cpp
    pid.cpp
)

target_include_directories(as06817_task03_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(as06817_task03_core PUBLIC cxx_std_17)

add_executable(as06817_task03_app main.cpp)
target_link_libraries(as06817_task03_app PRIVATE as06817_task03_core)
