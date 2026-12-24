add_executable(as06816_task_02 main.cpp)
target_compile_features(as06816_task_02 PRIVATE cxx_std_17)
target_compile_definitions(as06816_task_02 PRIVATE PLOT_SCRIPT="${CMAKE_CURRENT_SOURCE_DIR}/plot.py")
