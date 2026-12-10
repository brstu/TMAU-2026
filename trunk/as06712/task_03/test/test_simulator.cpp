#include <gtest/gtest.h>
#include "Simulation.h"
#include "LinearModel13.h"
#include "PIDController.h"

TEST(SimulatorTest, FixedStepsExecution) {
    // 1. Создаем объекты (напрямую, без unique_ptr)
    LinearModel13 model(0.5, 0.2, 1.0);
    PIDController pid(1.0, 0.1, 0.05, 0.1, 0.0, 100.0);
    
    // 2. Задаем локальные параметры для симуляции
    double target_temp = 50.0;
    SimMode mode = SimMode::FIXED_STEPS;
    int fixed_steps = 10;
    double epsilon = 0.05;

    // 3. Запускаем (передаем &model, так как функция ждет указатель)
    auto data = runSimulation(&model, pid, target_temp, mode, fixed_steps, epsilon);
    
    // 4. Проверяем результаты (используем data, а не results)
    // Массив должен содержать steps + 1 запись (начальное состояние + шаги)
    EXPECT_EQ(data.size(), fixed_steps + 1);
    // Проверяем, что последний шаг равен 10
    EXPECT_EQ(data.back().step, fixed_steps);
}