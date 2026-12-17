/**
 * @file test.cpp
 * @brief Модуль автоматического тестирования математических моделей
 * и PID-регулятора.
 *
 * Содержит тесты Google Test для проверки:
 * - вычислений линейной модели 1.10;
 * - задержки входного сигнала;
 * - насыщения нелинейной модели 2.2;
 * - вычислений дифференциальной модели 3.4;
 * - ограничения управляющего сигнала PID-регулятора;
 * - работы механизма anti-windup;
 * - сброса состояния регулятора;
 * - обработки некорректного шага времени.
 */

#include <gtest/gtest.h>
#include <stdexcept>

#include "Model.h"
#include "PIDController.h"

// ==========================================
// ТЕСТЫ МОДЕЛЕЙ
// ==========================================

/** @brief Проверяет вычисления линейной модели 1.10. */
TEST(ModelTest, Model110Calculation)
{
    Model110 model(0.5, 0.3, 0.1);
    model.reset(0.0);

    EXPECT_DOUBLE_EQ(model.step(1.0, 1.0), 0.3);
}

/** @brief Проверяет задержку входного сигнала на два шага. */
TEST(ModelTest, Model110InputDelay)
{
    Model110 model(0.0, 0.0, 1.0);
    model.reset(0.0);

    EXPECT_DOUBLE_EQ(model.step(1.0, 1.0), 0.0);
    EXPECT_DOUBLE_EQ(model.step(0.0, 1.0), 0.0);
    EXPECT_DOUBLE_EQ(model.step(0.0, 1.0), 1.0);
}

/** @brief Проверяет ограничение положительного управляющего воздействия модели 2.2. */
TEST(ModelTest, Model22Saturation)
{
    Model22 model(0.5, 0.3, -1.0, 1.0);
    model.reset(0.0);

    EXPECT_DOUBLE_EQ(model.step(2.0, 1.0), 0.3);
}

/** @brief Проверяет ограничение отрицательного управляющего воздействия модели 2.2. */
TEST(ModelTest, Model22NegativeSaturation)
{
    Model22 model(0.0, 1.0, -1.0, 1.0);
    model.reset(0.0);

    EXPECT_DOUBLE_EQ(model.step(-2.0, 1.0), -1.0);
}

/** @brief Проверяет вычисления дифференциальной модели 3.4. */
TEST(ModelTest, Model34Calculation)
{
    Model34 model(0.1);
    model.reset(1.0);

    EXPECT_NEAR(model.step(0.0, 1.0), 0.9, 1e-12);
}

// ==========================================
// ТЕСТЫ PID-РЕГУЛЯТОРА
// ==========================================

/** @brief Проверяет ограничение управляющего сигнала PID-регулятора. */
TEST(PIDTest, ControlSignalLimit)
{
    PIDController pid(10.0, 0.0, 0.0, 1.0, -1.0, 1.0);

    double control = pid.calculate(10.0, 0.0);

    EXPECT_LE(control, 1.0);
    EXPECT_GE(control, -1.0);
}

/** @brief Проверяет работу anti-windup при верхнем насыщении. */
TEST(PIDTest, AntiWindupUpperLimit)
{
    PIDController pid(0.0, 1.0, 0.0, 1.0, -1.0, 1.0);

    double first = pid.calculate(10.0, 0.0);
    double second = pid.calculate(10.0, 0.0);
    double third = pid.calculate(10.0, 0.0);

    EXPECT_DOUBLE_EQ(first, 1.0);
    EXPECT_DOUBLE_EQ(second, 1.0);
    EXPECT_DOUBLE_EQ(third, 1.0);
}

/** @brief Проверяет работу anti-windup при нижнем насыщении. */
TEST(PIDTest, AntiWindupLowerLimit)
{
    PIDController pid(0.0, 1.0, 0.0, 1.0, -1.0, 1.0);

    double first = pid.calculate(-10.0, 0.0);
    double second = pid.calculate(-10.0, 0.0);

    EXPECT_DOUBLE_EQ(first, -1.0);
    EXPECT_DOUBLE_EQ(second, -1.0);
}

/** @brief Проверяет сброс внутреннего состояния PID-регулятора. */
TEST(PIDTest, ResetController)
{
    PIDController pid(1.0, 0.1, 0.0, 1.0, -10.0, 10.0);

    pid.calculate(2.0, 0.0);
    pid.reset();

    double control = pid.calculate(0.0, 0.0);

    EXPECT_DOUBLE_EQ(control, 0.0);
}

/** @brief Проверяет обработку некорректного шага времени. */
TEST(PIDTest, InvalidTimeStep)
{
    EXPECT_THROW(
        PIDController(1.0, 0.1, 0.0, 0.0, -1.0, 1.0),
        std::invalid_argument
    );
}