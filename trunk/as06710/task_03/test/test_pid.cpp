#include <gtest/gtest.h>

#include <stdexcept>

#include "PID.h"

TEST(PidTest, ZeroGivesZeroControl)
{
    PID pid(0.0, 0.0, 0.0, 1.0);
    EXPECT_DOUBLE_EQ(pid.compute(5.0, 0.0), 0.0);
    EXPECT_DOUBLE_EQ(pid.compute(3.0, 0.0), 0.0);
}

TEST(PidTest, PureProportional)
{
    PID pid(2.0, 0.0, 0.0, 1.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0,  0.0), 2.0);
    EXPECT_DOUBLE_EQ(pid.compute(1.0,  0.0), 2.0);
    EXPECT_DOUBLE_EQ(pid.compute(0.5,  0.0), 1.0);
    EXPECT_DOUBLE_EQ(pid.compute(-1.5, 0.0), -3.0);
}

TEST(PidTest, PureIntegralAccumulates)
{
    PID pid(0.0, 0.5, 0.0, 2.0);
    EXPECT_NEAR(pid.compute(0.2, 0.0), 0.2, 1e-12);
    EXPECT_NEAR(pid.compute(0.2, 0.0), 0.4, 1e-12);
    EXPECT_NEAR(pid.compute(0.2, 0.0), 0.6, 1e-12);
    EXPECT_NEAR(pid.compute(-0.4, 0.0), 0.2, 1e-12);
}

TEST(PidTest, PureDerivative)
{
    PID pid(0.0, 0.0, 1.5, 0.5);
    EXPECT_NEAR(pid.compute(1.0, 0.0), 3.0, 1e-12);
    EXPECT_NEAR(pid.compute(1.0, 0.0), 0.0, 1e-12);
    EXPECT_NEAR(pid.compute(0.0, 0.0), -3.0, 1e-12);
}

TEST(PidTest, ConstantErrorSettles)
{
    PID pid(1.0, 0.0, 0.5, 1.0);
    EXPECT_NEAR(pid.compute(2.0, 0.0), 3.0, 1e-12);
    EXPECT_NEAR(pid.compute(2.0, 0.0), 2.0, 1e-12);
    EXPECT_NEAR(pid.compute(2.0, 0.0), 2.0, 1e-12);
}

TEST(PidTest, ActuatorLimits)
{
    PID pid(100.0, 0.0, 0.0, 1.0, -10.0, 10.0);
    EXPECT_DOUBLE_EQ(pid.compute(100.0, 0.0),  10.0);
    EXPECT_DOUBLE_EQ(pid.compute(-100.0, 0.0), -10.0);
}

TEST(PidTest, AntiWindup)
{
    PID pid(1.0, 1.0, 0.0, 1.0, -5.0, 5.0);
    for (int i = 0; i < 100; ++i)
        EXPECT_LE(pid.compute(100.0, 0.0), 5.0);

    EXPECT_LE(pid.compute(0.0, 0.0), 5.0);
}

TEST(PidTest, ResetClearsMemory)
{
    PID pid(1.0, 1.0, 1.0, 1.0);
    pid.compute(10.0, 0.0);
    pid.compute(7.0, 0.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.compute(0.0, 0.0), 0.0);
}

TEST(PidTest, GainAccessors)
{
    PID pid(1.0, 0.5, 0.25, 0.1);
    EXPECT_DOUBLE_EQ(pid.getKp(), 1.0);
    EXPECT_DOUBLE_EQ(pid.getKi(), 0.5);
    EXPECT_DOUBLE_EQ(pid.getKd(), 0.25);
    EXPECT_DOUBLE_EQ(pid.getDt(), 0.1);
}

TEST(PidTest, InvalidParametersThrow)
{
    EXPECT_THROW(PID(1.0, 1.0, 1.0,  0.0), std::invalid_argument);
    EXPECT_THROW(PID(1.0, 1.0, 1.0, -1.0), std::invalid_argument);
    EXPECT_THROW(PID(1.0, 1.0, 1.0,  1.0,  5.0, -5.0), std::invalid_argument);
}