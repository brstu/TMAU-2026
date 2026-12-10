/**
 * @file test_pid.cpp
 * @brief Модульные тесты дискретного инкрементного ПИД-регулятора.
 */

#include <gtest/gtest.h>

#include "../src/pid_regulator.h"

TEST(PidRegulatorTest, InitialState) {
    PidRegulator pid(1.0, 0.0, 0.0, 0.1);
    const double u = pid.compute(1.0, 0.0);
    EXPECT_NEAR(u, 1.0, 1e-6);
}

TEST(PidRegulatorTest, ProportionalPartWorksOnErrorIncrement) {
    PidRegulator pid(1.0, 0.0, 0.0, 0.1);

    EXPECT_NEAR(pid.compute(1.0, 0.0), 1.0, 1e-6);
    // Ошибка не изменилась, поэтому приращение равно нулю.
    EXPECT_NEAR(pid.compute(1.0, 0.0), 1.0, 1e-6);
    // Ошибка уменьшилась на 0.5, приращение равно -0.5.
    EXPECT_NEAR(pid.compute(1.0, 0.5), 0.5, 1e-6);
}

TEST(PidRegulatorTest, IntegralPartAccumulatesControl) {
    PidRegulator pid(0.0, 1.0, 0.0, 0.1);

    // Первый такт: 0 + 1.0 * 1.0 * 0.1 = 0.1
    EXPECT_NEAR(pid.compute(1.0, 0.0), 0.1, 1e-6);
    // Второй такт: 0.1 + 0.1 = 0.2
    EXPECT_NEAR(pid.compute(1.0, 0.0), 0.2, 1e-6);
}

TEST(PidRegulatorTest, DerivativePartReactsToErrorJump) {
    PidRegulator pid(0.0, 0.0, 1.0, 0.1);

    // Дифференциальная составляющая: (1.0/0.1) * (1.0 - 2*0 + 0) = 10.0
    EXPECT_NEAR(pid.compute(1.0, 0.0), 10.0, 1e-6);
    // На втором такте вторая разность ошибки равна -1, поэтому u = 10 - 10 = 0.
    EXPECT_NEAR(pid.compute(1.0, 0.0), 0.0, 1e-6);
    // При неизменной ошибке дифференциальная составляющая обнуляется.
    EXPECT_NEAR(pid.compute(1.0, 0.0), 0.0, 1e-6);
}

TEST(PidRegulatorTest, LimitClamping) {
    PidRegulator pid(10.0, 0.0, 0.0, 0.1);
    pid.setLimits(-5.0, 5.0);
    const double u = pid.compute(10.0, 0.0);
    EXPECT_NEAR(u, 5.0, 1e-6);
}

TEST(PidRegulatorTest, AntiWindupKeepsControlInsideLimits) {
    PidRegulator pid(0.0, 1.0, 0.0, 0.1);
    pid.setLimits(-0.05, 0.05);

    for (int i = 0; i < 100; ++i) {
        const double u = pid.compute(1.0, 0.0);
        EXPECT_GE(u, -0.05);
        EXPECT_LE(u, 0.05);
    }
    EXPECT_NEAR(pid.compute(1.0, 0.0), 0.05, 1e-6);
}

TEST(PidRegulatorTest, InvalidTimeStepReturnsPreviousControl) {
    PidRegulator pid(1.0, 1.0, 1.0, 0.0);
    EXPECT_NEAR(pid.compute(1.0, 0.0), 0.0, 1e-12);
}

TEST(PidRegulatorTest, ResetFunctionality) {
    PidRegulator pid(1.0, 0.1, 0.01, 0.1);
    pid.compute(1.0, 0.0);
    pid.compute(1.0, 0.5);
    pid.reset();

    PidRegulator reference(1.0, 0.1, 0.01, 0.1);
    EXPECT_NEAR(pid.compute(1.0, 0.0), reference.compute(1.0, 0.0), 1e-6);
}
