/**
 * @file test_pid.cpp
 * @brief Модульные тесты дискретного ПИД-регулятора.
 */

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>

#include "PID.h"
#include "test_config.h"

/**
 * @brief Пропорциональная составляющая без интеграла и производной.
 */
TEST(PidTest, ProportionalOnly) {
    PID pid(2.0, 0.0, 0.0, 1.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 0.0), 20.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 8.0), 4.0);
}

/**
 * @brief Интегральная составляющая накапливает ошибку с шагом dt.
 */
TEST(PidTest, IntegralAccumulates) {
    PID pid(0.0, 1.0, 0.0, 1.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 0.0), 10.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 0.0), 20.0);
    EXPECT_DOUBLE_EQ(pid.getIntegral(), 20.0);
}

/**
 * @brief Производная реагирует на изменение ошибки.
 */
TEST(PidTest, DerivativeReactsToErrorChange) {
    PID pid(0.0, 0.0, 2.0, 1.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 0.0), 20.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 0.0), 0.0);
}

/**
 * @brief Верхнее насыщение ограничивает выход и не копит интеграл.
 */
TEST(PidTest, UpperSaturationHasAntiWindup) {
    PID pid(100.0, 1.0, 0.0, 1.0, -10.0, 10.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0, 0.0), 10.0);
    EXPECT_DOUBLE_EQ(pid.getIntegral(), 0.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0, 0.0), 10.0);
    EXPECT_DOUBLE_EQ(pid.getIntegral(), 0.0);
}

/**
 * @brief Нижнее насыщение симметрично верхнему.
 */
TEST(PidTest, LowerSaturationHasAntiWindup) {
    PID pid(100.0, 1.0, 0.0, 1.0, -5.0, 5.0);
    EXPECT_DOUBLE_EQ(pid.compute(-1.0, 0.0), -5.0);
    EXPECT_DOUBLE_EQ(pid.getIntegral(), 0.0);
}

/**
 * @brief Сброс обнуляет память регулятора, сохраняя настройки.
 */
TEST(PidTest, ResetClearsState) {
    PID pid(1.0, 1.0, 1.0, 0.5);
    pid.compute(4.0, 1.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.getIntegral(), 0.0);
    EXPECT_DOUBLE_EQ(pid.getKp(), 1.0);
    EXPECT_DOUBLE_EQ(pid.getKi(), 1.0);
    EXPECT_DOUBLE_EQ(pid.getKd(), 1.0);
    EXPECT_DOUBLE_EQ(pid.getDt(), 0.5);
}

/**
 * @brief Недопустимые параметры отвергаются в конструкторе.
 */
TEST(PidTest, RejectsInvalidParameters) {
    EXPECT_THROW(PID(1.0, 0.0, 0.0, 0.0), std::invalid_argument);
    EXPECT_THROW(PID(1.0, 0.0, 0.0, -1.0), std::invalid_argument);
    EXPECT_THROW(PID(1.0, 0.0, 0.0, 1.0, 5.0, -5.0), std::invalid_argument);
    EXPECT_THROW(PID(std::nan(""), 0.0, 0.0, 1.0), std::invalid_argument);
}

/**
 * @brief Ошибка вычисляется как w - y.
 */
TEST(PidTest, ErrorUsesSetpointMinusOutput) {
    PID pid(1.0, 0.0, 0.0, 1.0);
    EXPECT_DOUBLE_EQ(pid.compute(3.0, 5.0), -2.0);
}
