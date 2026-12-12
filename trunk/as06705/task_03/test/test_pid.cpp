#include "PIDController.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

TEST(PIDController, ProportionalOutput) {
    PIDController pid(2.0,0.0,0.0,0.1,-10,10);
    EXPECT_DOUBLE_EQ(pid.update(3.0),6.0);
}
TEST(PIDController, OutputIsLimited) {
    PIDController pid(10.0,0.0,0.0,0.1,-2,2);
    EXPECT_DOUBLE_EQ(pid.update(5.0),2.0);
}
TEST(PIDController, ResetClearsHistory) {
    PIDController pid(1.0,1.0,1.0,0.1,-100,100);
    pid.update(2.0); pid.reset();
    EXPECT_DOUBLE_EQ(pid.update(1.0),1.1);
}
TEST(PIDController, RejectsInvalidTimeStep) {
    EXPECT_THROW(PIDController(1,0,0,0),std::invalid_argument);
}
