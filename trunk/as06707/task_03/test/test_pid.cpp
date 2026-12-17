#include <gtest/gtest.h>
#include "../src/PIDController.h"

TEST(PIDTests, PropAction) {
    PIDController pid(2.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 8.0), 4.0); // e=2, u=4
}

TEST(PIDTests, IntegrAction) {
    PIDController pid(0.0, 1.0, 0.0);
    pid.compute(10.0, 8.0);
    EXPECT_DOUBLE_EQ(pid.compute(10.0, 8.0), 4.0); // Integral = 4
}