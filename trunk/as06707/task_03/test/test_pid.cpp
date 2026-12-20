#include <gtest/gtest.h>
#include <stdexcept>
#include "../src/PIDController.h"

TEST(PIDTests, ProportionalAction) {
    PIDController pid(2.0, 0.0, 0.0, 1.0, -10.0, 10.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 8.0), 4.0);
}

TEST(PIDTests, IntegralAction) {
    PIDController pid(0.0, 1.0, 0.0, 1.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 8.0), 2.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 8.0), 4.0);
}

TEST(PIDTests, AntiWindup) {
    PIDController pid(0.0, 1.0, 0.0, 1.0, -5.0, 5.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 0.0), 5.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 0.0), 5.0);
}

TEST(PIDTests, FirstStepDerivativeZero) {
    PIDController pid(0.0, 0.0, 1.0, 1.0);
    EXPECT_DOUBLE_EQ(pid.compute(2.0, 0.0), 0.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0, 0.0), -1.0);
}

TEST(PIDTests, InvalidDt) {
    EXPECT_THROW(PIDController(1.0, 0.0, 0.0, 0.0), std::invalid_argument);
}