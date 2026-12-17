#include <gtest/gtest.h>

#include "PidController.h"

TEST(PidController, ProportionalTerm) {
    PidController pid(PidGains{2.0, 0.0, 0.0}, 1.0, -10.0, 10.0);
    EXPECT_NEAR(pid.update(1.0, 0.0), 2.0, 1e-12);
}

TEST(PidController, OutputIsClampedToUpperLimit) {
    PidController pid(PidGains{10.0, 0.0, 0.0}, 1.0, -1.0, 1.0);
    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 1.0);
}

TEST(PidController, OutputIsClampedToLowerLimit) {
    PidController pid(PidGains{10.0, 0.0, 0.0}, 1.0, -1.0, 1.0);
    EXPECT_DOUBLE_EQ(pid.update(-1.0, 0.0), -1.0);
}

TEST(PidController, IntegralAccumulatesError) {
    PidController pid(PidGains{0.0, 1.0, 0.0}, 1.0, -100.0, 100.0);

    EXPECT_NEAR(pid.update(1.0, 0.0), 1.0, 1e-12);
    EXPECT_NEAR(pid.update(1.0, 0.0), 2.0, 1e-12);
    EXPECT_NEAR(pid.integral(), 2.0, 1e-12);
}

TEST(PidController, IntegralDoesNotGrowWithoutError) {
    PidController pid(PidGains{0.0, 1.0, 0.0}, 1.0, -100.0, 100.0);
    pid.update(1.0, 1.0);  // e = 0
    EXPECT_DOUBLE_EQ(pid.integral(), 0.0);
    EXPECT_DOUBLE_EQ(pid.update(1.0, 1.0), 0.0);
}

TEST(PidController, DerivativeReactsToErrorChange) {
    PidController pid(PidGains{0.0, 0.0, 1.0}, 1.0, -100.0, 100.0);

    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 0.0);  // первый шаг: нет предыдущей ошибки
    // e было 1, стало 0 -> d = (0 - 1) / 1 = -1
    EXPECT_NEAR(pid.update(0.0, 0.0), -1.0, 1e-12);
}

TEST(PidController, AntiWindupFreezesIntegralWhenSaturated) {
    PidController pid(PidGains{0.0, 1.0, 0.0}, 1.0, -1.0, 1.0);

    for (int i = 0; i < 5; ++i) {
        EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 1.0);
    }

    // Интеграл не должен разгоняться выше значения, достигнутого к моменту насыщения.
    EXPECT_NEAR(pid.integral(), 1.0, 1e-12);
}

TEST(PidController, ResetClearsState) {
    PidController pid(PidGains{1.0, 1.0, 1.0}, 1.0, -10.0, 10.0);
    pid.update(1.0, 0.0);
    pid.reset();

    EXPECT_DOUBLE_EQ(pid.integral(), 0.0);
    EXPECT_DOUBLE_EQ(pid.previousError(), 0.0);
    EXPECT_DOUBLE_EQ(pid.lastOutput(), 0.0);
}

TEST(PidController, StoresGainsAndLastOutput) {
    PidController pid(PidGains{1.5, 0.5, 0.0}, 1.0, -10.0, 10.0);
    const double output = pid.update(2.0, 0.0);

    EXPECT_DOUBLE_EQ(pid.gains().kp, 1.5);
    EXPECT_DOUBLE_EQ(pid.gains().ki, 0.5);
    EXPECT_DOUBLE_EQ(pid.lastOutput(), output);
}

TEST(PidController, UsesDiscretizationStep) {
    PidController pid(PidGains{0.0, 1.0, 0.0}, 0.5, -100.0, 100.0);
    // Интеграл: 1 * 1 * 0.5 = 0.5
    EXPECT_NEAR(pid.update(1.0, 0.0), 0.5, 1e-12);
}
