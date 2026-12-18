cmake_minimum_required(VERSION 3.14)
project(PidControl LANGUAGES CXX)

# Keep the original local build entry point (run_all.bat).
# The same target definitions are also loaded when the course repository
# calls add_subdirectory(trunk/as06719/task_03/src).
include("${CMAKE_CURRENT_SOURCE_DIR}/src/CMakeLists.txt")
