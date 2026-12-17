cmake_minimum_required(VERSION 3.15)
project(TMAU_Task_03_Variant_1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(LAB1 ${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src)

add_executable(tmau_task_03
    main.cpp
    PID.cpp
    Simulation.cpp
    ${LAB1}/Model_1_1.cpp
    ${LAB1}/Model_2_3.cpp
    ${LAB1}/Model_3_5.cpp
    ${LAB1}/Signal.cpp
)
target_include_directories(tmau_task_03 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${LAB1})
if(MSVC)
    target_compile_options(tmau_task_03 PRIVATE /utf-8)
endif()

add_custom_command(TARGET tmau_task_03 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/plot.py
            $<TARGET_FILE_DIR:tmau_task_03>
)