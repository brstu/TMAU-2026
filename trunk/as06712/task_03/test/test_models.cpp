#include <gtest/gtest.h>
#include "ODE37.h"
#include "LinearModel13.h"

TEST(ModelsTest, ODE37_MathCheck) {
    // Модель: dy/dt = -e^a * y + b * u
    // Возьмем a = 0 (тогда e^0 = 1), b = 2, dt = 1.0
    ODE37 model(0.0, 2.0, 1.0);
    
    // Начальное состояние y = 0
    // Подаем u = 1.0
    // dy = -1*0 + 2*1 = 2
    // y_new = 0 + 1.0 * 2 = 2.0
    EXPECT_DOUBLE_EQ(model.step(1.0), 2.0);
}

TEST(ModelsTest, LinearModel13_MathCheck) {
    // Модель: y_k = a1*y_k-1 + a2*y_k-2 + b*u
    // a1 = 0.5, a2 = 0.2, b = 1.0
    LinearModel13 model(0.5, 0.2, 1.0);
    
    // Первый шаг (y_curr = 0, y_prev = 0)
    // y_next = 0.5*0 + 0.2*0 + 1.0 * 10.0 = 10.0
    EXPECT_DOUBLE_EQ(model.step(10.0), 10.0);
    
    // Второй шаг (y_curr = 10.0, y_prev = 0)
    // y_next = 0.5*10 + 0.2*0 + 1.0 * 10.0 = 5 + 0 + 10 = 15.0
    EXPECT_DOUBLE_EQ(model.step(10.0), 15.0);
}