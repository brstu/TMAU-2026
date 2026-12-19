#include "pid_controller.h"
#include <gtest/gtest.h>
#include <stdexcept>

TEST(PIDControllerTest, PositiveErrorProducesPositiveControl) {
    PIDController pid({ 2.0, 0.0, 0.0, -100.0, 100.0 });
    EXPECT_DOUBLE_EQ(pid.calculate(10.0, 5.0, 1.0), 10.0);
}

TEST(PIDControllerTest, OutputIsLimitedByActuator) {
    PIDController pid({ 10.0, 0.0, 0.0, -50.0, 50.0 });
    EXPECT_DOUBLE_EQ(pid.calculate(100.0, 0.0, 1.0), 50.0);
}

TEST(PIDControllerTest, RejectsInvalidParameters) {
    EXPECT_THROW(PIDController({ -1.0, 0.0, 0.0, -100.0, 100.0 }),
        std::invalid_argument);
    EXPECT_THROW(PIDController({ 1.0, 0.0, 0.0, 100.0, 50.0 }),
        std::invalid_argument);

    PIDController ok({ 1.0, 0.0, 0.0, -100.0, 100.0 });
    EXPECT_THROW(ok.calculate(1.0, 0.0, 0.0), std::invalid_argument);
}