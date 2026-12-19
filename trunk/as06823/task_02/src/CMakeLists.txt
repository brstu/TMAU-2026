cmake_minimum_required(VERSION 3.16)

project(as06823_task_02 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(as06823_task_02
    main.cpp
)

target_include_directories(as06823_task_02 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

if(MSVC)
    target_compile_options(as06823_task_02 PRIVATE /W4)
else()
    target_compile_options(as06823_task_02 PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()