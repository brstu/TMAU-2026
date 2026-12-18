#include "PIDController.h"
#include <gtest/gtest.h>
#include <stdexcept>

TEST(PIDControllerTest, ProportionalOutput) {
    PIDController pid(2.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 0.0, 0.1), 2.0);
}

TEST(PIDControllerTest, OutputIsLimited) {
    PIDController pid(100.0, 0.0, 0.0, -3.0, 3.0);
    EXPECT_DOUBLE_EQ(pid.calculate(10.0, 0.0, 0.1), 3.0);
}

TEST(PIDControllerTest, ResetClearsState) {
    PIDController pid(1.0, 1.0, 0.0);
    pid.calculate(1.0, 0.0, 0.1);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 0.0, 0.1), 1.1);
}

TEST(PIDControllerTest, RejectsInvalidTimeStep) {
    PIDController pid(1.0, 0.0, 0.0);
    EXPECT_THROW(pid.calculate(1.0, 0.0, 0.0), std::invalid_argument);
}

TEST(PIDControllerTest, RejectsInvalidLimits) {
    EXPECT_THROW(PIDController(1.0, 0.0, 0.0, 2.0, 1.0), std::invalid_argument);
}

TEST(PIDControllerTest, IntegralDoesNotAccumulateDuringSaturation) {
    PIDController pid(2.0, 1.0, 0.0, -3.0, 3.0);

    EXPECT_DOUBLE_EQ(pid.calculate(3.0, 0.0, 1.0), 3.0);
    EXPECT_DOUBLE_EQ(pid.calculate(0.5, 0.0, 1.0), 1.5);
}

TEST(PIDControllerTest, DerivativeRespondsToErrorChange) {
    PIDController pid(0.0, 0.0, 1.0);

    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 0.0, 0.25), 0.0);
    EXPECT_DOUBLE_EQ(pid.calculate(1.0, 0.5, 0.25), -2.0);
}

TEST(PIDControllerTest, NegativeOutputIsLimited) {
    PIDController pid(10.0, 0.0, 0.0, -3.0, 3.0);

    EXPECT_DOUBLE_EQ(pid.calculate(0.0, 1.0, 0.1), -3.0);
}