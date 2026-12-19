# Путь к первой лабе
set(LAB1_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")

# Создаем исполняемый файл (БЕЗ отдельной библиотеки!)
add_executable(task_03_app
    main.cpp
    PIDController.cpp
    Simulation.cpp
)

target_include_directories(task_03_app PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${LAB1_SRC_DIR}
)

# Включаем покрытие ДЛЯ ВСЕГО ПРИЛОЖЕНИЯ СРАЗУ
target_compile_options(task_03_app PRIVATE -g -O0 --coverage)
target_link_options(task_03_app PRIVATE --coverage)