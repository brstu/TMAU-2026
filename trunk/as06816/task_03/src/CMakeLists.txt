# CI: this directory is added by the repository-level CMakeLists.txt.
add_executable(as06816_task_03 main.cpp)
target_compile_features(as06816_task_03 PRIVATE cxx_std_17)

target_include_directories(as06816_task_03 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

configure_file(plot.py
    "${CMAKE_CURRENT_BINARY_DIR}/plot.py"
    COPYONLY
)

target_compile_definitions(as06816_task_03 PRIVATE
    PLOT_SCRIPT="${CMAKE_CURRENT_BINARY_DIR}/plot.py"
)
