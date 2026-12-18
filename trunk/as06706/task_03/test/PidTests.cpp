#include "PidController.h"

#include <gtest/gtest.h>

#include <stdexcept>

TEST(PidControllerTests, RejectsNonPositiveTimeStep) {
    EXPECT_THROW(PidController(1.0, 0.0, 0.0, 0.0, -1.0, 1.0), std::invalid_argument);
    EXPECT_THROW(PidController(1.0, 0.0, 0.0, -0.5, -1.0, 1.0), std::invalid_argument);
}

TEST(PidControllerTests, RejectsInvalidOutputLimits) {
    EXPECT_THROW(PidController(1.0, 0.0, 0.0, 0.5, 1.0, 1.0), std::invalid_argument);
    EXPECT_THROW(PidController(1.0, 0.0, 0.0, 0.5, 1.0, -1.0), std::invalid_argument);
}

TEST(PidControllerTests, ProportionalPartWorks) {
    PidController pid(2.0, 0.0, 0.0, 0.5, -10.0, 10.0);

    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 2.0);
    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.5), 1.0);
}

TEST(PidControllerTests, IntegralAccumulatesError) {
    PidController pid(0.0, 1.0, 0.0, 0.5, -10.0, 10.0);

    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 0.5);
    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 1.0);
    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 1.5);
    EXPECT_DOUBLE_EQ(pid.integral(), 1.5);
}

TEST(PidControllerTests, DerivativeIsZeroOnFirstStep) {
    PidController pid(0.0, 0.0, 1.0, 0.5, -10.0, 10.0);

    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 0.0);
    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.5), -1.0);
}

TEST(PidControllerTests, OutputIsLimited) {
    PidController pid(100.0, 0.0, 0.0, 0.5, -1.0, 1.0);

    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 1.0);
    EXPECT_DOUBLE_EQ(pid.update(-1.0, 0.0), -1.0);
}

TEST(PidControllerTests, AntiWindupFreezesIntegralDuringSaturation) {
    PidController pid(0.0, 1.0, 0.0, 1.0, -1.0, 1.0, true);

    for (int step = 0; step < 20; ++step) {
        EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 1.0);
    }

    EXPECT_LE(pid.integral(), 1.0);
    EXPECT_DOUBLE_EQ(pid.update(0.0, 1.0), 0.0);
}

TEST(PidControllerTests, WithoutAntiWindupIntegralKeepsGrowing) {
    PidController pid(0.0, 1.0, 0.0, 1.0, -1.0, 1.0, false);

    for (int step = 0; step < 20; ++step) {
        EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), 1.0);
    }

    EXPECT_DOUBLE_EQ(pid.integral(), 20.0);
    EXPECT_DOUBLE_EQ(pid.update(0.0, 1.0), 1.0);
}

TEST(PidControllerTests, ResetClearsState) {
    PidController pid(0.8, 0.4, 0.05, 0.5, -10.0, 10.0);
    const double first = pid.update(1.0, 0.0);
    pid.update(1.0, 0.2);
    pid.update(1.0, 0.4);

    pid.reset();

    EXPECT_DOUBLE_EQ(pid.integral(), 0.0);
    EXPECT_DOUBLE_EQ(pid.update(1.0, 0.0), first);
}

TEST(PidControllerTests, GettersReturnConfiguration) {
    PidController pid(0.8, 0.4, 0.05, 0.5, -10.0, 10.0);

    EXPECT_DOUBLE_EQ(pid.kp(), 0.8);
    EXPECT_DOUBLE_EQ(pid.ki(), 0.4);
    EXPECT_DOUBLE_EQ(pid.kd(), 0.05);
    EXPECT_DOUBLE_EQ(pid.dt(), 0.5);
    EXPECT_DOUBLE_EQ(pid.uMin(), -10.0);
    EXPECT_DOUBLE_EQ(pid.uMax(), 10.0);
}
