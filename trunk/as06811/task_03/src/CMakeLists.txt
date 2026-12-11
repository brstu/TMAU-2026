cmake_minimum_required(VERSION 3.16)
project(as06811_task03_src LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(as06811_pid_core STATIC
    ControlLoopEngine.cpp
    DiscretePid.cpp
    TerminalMenu.cpp
    Variant10Plants.cpp
)

target_include_directories(as06811_pid_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(as06811_pid_cli
    app_entry.cpp
)

target_link_libraries(as06811_pid_cli
    PRIVATE
        as06811_pid_core
)