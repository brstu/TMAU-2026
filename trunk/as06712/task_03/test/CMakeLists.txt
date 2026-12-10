# Путь к первой лабе (нужен и здесь тоже)
set(LAB1_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")

# Создаем тесты. Обрати внимание: сюда тоже включены PIDController.cpp и Simulation.cpp
add_executable(test_pid 
    test_pid.cpp 
    test_models.cpp 
    test_simulator.cpp
    ../src/PIDController.cpp
    ../src/Simulation.cpp
)

target_include_directories(test_pid PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/../src
    ${LAB1_SRC_DIR}
)

# Включаем покрытие для тестов
target_compile_options(test_pid PRIVATE -g -O0 --coverage)
target_link_options(test_pid PRIVATE --coverage)

# Линкуем с GTest
target_link_libraries(test_pid PRIVATE 
    gtest 
    gtest_main
)

add_test(NAME PID_Tests COMMAND test_pid)