#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

#include "PidController.h"

TEST(PidControllerTest, ValidatesGainsAndLimits) {
    PidGains badDt;
    badDt.dt = 0.0;
    EXPECT_THROW((void)PidController(badDt), std::invalid_argument);

    PidGains badBounds;
    badBounds.uMin = 50.0;
    badBounds.uMax = 10.0;
    EXPECT_THROW((void)PidController(badBounds), std::invalid_argument);

    PidGains badNaN;
    badNaN.kp = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW((void)PidController(badNaN), std::invalid_argument);
}

TEST(PidControllerTest, TimeConstantsMatchIncrementalCoefficientsQ0Q1Q2) {
    // K = 10, T = 0.2, Td = 0.05, dt = 0.1 => Kp = 10, Ki = 50, Kd = 0.5
    const PidController pid = PidController::fromTimeConstants(10.0, 0.2, 0.05, 0.1);
    EXPECT_NEAR(pid.gains().kp, 10.0, 1.0e-9);
    EXPECT_NEAR(pid.gains().ki, 50.0, 1.0e-9);
    EXPECT_NEAR(pid.gains().kd, 0.5, 1.0e-9);

    // q0 = K * (1 + Td / dt) + Ki * dt = 10 * 1.5 + 50 * 0.1 = 20
    EXPECT_NEAR(pid.q0(), 20.0, 1.0e-9);
    // q1 = -(Kp + 2 * Kd / dt) = -(10 + 10) = -20
    EXPECT_NEAR(pid.q1(), -20.0, 1.0e-9);
    // q2 = Kd / dt = 5
    EXPECT_NEAR(pid.q2(), 5.0, 1.0e-9);
}

TEST(PidControllerTest, ProportionalOnlyControlComputesExactIncrements) {
    PidGains gains;
    gains.kp = 2.0;
    gains.ki = 0.0;
    gains.kd = 0.0;
    gains.dt = 0.1;
    gains.uMin = -1000.0;
    gains.uMax = 1000.0;

    PidController pid(gains);
    const PidStepOutput step1 = pid.compute(10.0, 0.0);
    EXPECT_NEAR(step1.error, 10.0, 1.0e-9);
    EXPECT_NEAR(step1.control, 20.0, 1.0e-9);
    EXPECT_FALSE(step1.saturated);

    const PidStepOutput step2 = pid.compute(10.0, 4.0);
    EXPECT_NEAR(step2.error, 6.0, 1.0e-9);
    EXPECT_NEAR(step2.control, 12.0, 1.0e-9);

    pid.reset();
    const PidStepOutput stepAfterReset = pid.compute(10.0, 0.0);
    EXPECT_NEAR(stepAfterReset.control, 20.0, 1.0e-9);
}

TEST(PidControllerTest, ClampsActuatorAndSuppressesIntegralWindup) {
    PidGains gains;
    gains.kp = 2.0;
    gains.ki = 5.0;
    gains.kd = 0.0;
    gains.dt = 0.1;
    gains.uMin = 0.0;
    gains.uMax = 10.0;
    gains.antiWindup = true;

    PidController pid(gains);
    const PidStepOutput out1 = pid.compute(50.0, 0.0);
    EXPECT_DOUBLE_EQ(out1.control, 10.0);
    EXPECT_TRUE(out1.saturated);
    EXPECT_DOUBLE_EQ(out1.iIncrement, 0.0);

    const PidStepOutput out2 = pid.compute(50.0, 50.0);
    // Error dropped from 50 to 0: P increment = 2 * (0 - 50) = -100, clamped cleanly to uMin = 0.
    EXPECT_DOUBLE_EQ(out2.control, 0.0);
    EXPECT_TRUE(out2.saturated);
}
