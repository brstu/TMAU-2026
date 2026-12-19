/**
 * @file pid_controller_tests.cpp
 * @brief Unit tests for the discrete PID controller.
 */
#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "pid_controller.hpp"

namespace {

using tmau::PidConfig;
using tmau::PidController;

/**
 * @brief Create a controller configuration with wide actuator limits.
 */
PidConfig wideLimits(double kp, double ki, double kd, double dt) {
    PidConfig config;
    config.kp = kp;
    config.ki = ki;
    config.kd = kd;
    config.dt = dt;
    config.uMin = -1000.0;
    config.uMax = 1000.0;
    return config;
}

TEST(PidControllerTest, ProportionalActionOnly) {
    PidController controller(wideLimits(2.0, 0.0, 0.0, 0.1));
    EXPECT_DOUBLE_EQ(controller.update(1.0), 2.0);
    EXPECT_DOUBLE_EQ(controller.terms().proportional, 2.0);
    EXPECT_DOUBLE_EQ(controller.terms().integral, 0.0);
    EXPECT_DOUBLE_EQ(controller.terms().derivative, 0.0);
}

TEST(PidControllerTest, IntegralAccumulates) {
    PidController controller(wideLimits(0.0, 1.0, 0.0, 0.1));
    EXPECT_NEAR(controller.update(1.0), 0.1, 1e-12);
    EXPECT_NEAR(controller.update(1.0), 0.2, 1e-12);
    EXPECT_NEAR(controller.update(1.0), 0.3, 1e-12);
    EXPECT_NEAR(controller.integral(), 0.3, 1e-12);
}

TEST(PidControllerTest, DerivativeKickIsSuppressedOnFirstStep) {
    PidController controller(wideLimits(0.0, 0.0, 1.0, 0.1));
    EXPECT_DOUBLE_EQ(controller.update(1.0), 0.0);
    EXPECT_DOUBLE_EQ(controller.terms().derivative, 0.0);

    // (2 - 1) / 0.1 = 10
    EXPECT_NEAR(controller.update(2.0), 10.0, 1e-12);
    EXPECT_NEAR(controller.terms().derivative, 10.0, 1e-12);
}

TEST(PidControllerTest, OutputIsClampedToUpperLimit) {
    PidConfig config = wideLimits(10.0, 0.0, 0.0, 0.1);
    config.uMax = 1.0;
    PidController controller(config);
    EXPECT_DOUBLE_EQ(controller.update(1.0), 1.0);
    EXPECT_TRUE(controller.terms().saturated);
}

TEST(PidControllerTest, OutputIsClampedToLowerLimit) {
    PidConfig config = wideLimits(10.0, 0.0, 0.0, 0.1);
    config.uMin = -1.0;
    PidController controller(config);
    EXPECT_DOUBLE_EQ(controller.update(-1.0), -1.0);
    EXPECT_TRUE(controller.terms().saturated);
}

TEST(PidControllerTest, AntiWindupFreezesIntegral) {
    PidConfig config;
    config.kp = 0.0;
    config.ki = 1.0;
    config.kd = 0.0;
    config.dt = 1.0;
    config.uMin = 0.0;
    config.uMax = 1.0;
    config.antiWindup = true;

    PidController controller(config);
    EXPECT_DOUBLE_EQ(controller.update(1.0), 1.0);
    EXPECT_DOUBLE_EQ(controller.update(1.0), 1.0);
    EXPECT_DOUBLE_EQ(controller.update(1.0), 1.0);
    EXPECT_DOUBLE_EQ(controller.integral(), 1.0);

    // Reverse the error: the frozen integral must unwind immediately.
    EXPECT_DOUBLE_EQ(controller.update(-1.0), 0.0);
    EXPECT_DOUBLE_EQ(controller.integral(), 0.0);
}

TEST(PidControllerTest, AntiWindupAccountsForPlantSaturation) {
    PidConfig config;
    config.kp = 0.0;
    config.ki = 1.0;
    config.kd = 0.0;
    config.dt = 1.0;
    config.uMin = 0.0;
    config.uMax = 10.0;
    config.antiWindup = true;

    PidController controller(config);

    // The controller itself allows 0...10, but the plant accepts only
    // 0...0.5.  The integral must stop exactly at the plant limit instead of
    // growing without bound.
    EXPECT_DOUBLE_EQ(controller.update(1.0, 0.0, 0.5), 0.5);
    EXPECT_DOUBLE_EQ(controller.integral(), 0.5);
    EXPECT_TRUE(controller.terms().plantSaturated);

    EXPECT_DOUBLE_EQ(controller.update(1.0, 0.0, 0.5), 0.5);
    EXPECT_DOUBLE_EQ(controller.integral(), 0.5);
}

TEST(PidControllerTest, PlantSaturationDoesNotChangeControllerOutput) {
    PidConfig config = wideLimits(2.0, 0.0, 0.0, 0.1);
    config.uMin = 0.0;
    config.uMax = 10.0;

    PidController controller(config);

    // The proportional term alone is 2.0, so the controller output remains
    // 2.0; the plant saturation is reported separately for diagnostics.
    EXPECT_DOUBLE_EQ(controller.update(1.0, 0.0, 0.5), 2.0);
    EXPECT_FALSE(controller.terms().saturated);
    EXPECT_TRUE(controller.terms().plantSaturated);
}

TEST(PidControllerTest, WithoutAntiWindupIntegralGrows) {
    PidConfig config;
    config.kp = 0.0;
    config.ki = 1.0;
    config.kd = 0.0;
    config.dt = 1.0;
    config.uMin = 0.0;
    config.uMax = 1.0;
    config.antiWindup = false;

    PidController controller(config);
    EXPECT_DOUBLE_EQ(controller.update(1.0), 1.0);
    EXPECT_DOUBLE_EQ(controller.update(1.0), 1.0);
    EXPECT_DOUBLE_EQ(controller.update(1.0), 1.0);
    EXPECT_DOUBLE_EQ(controller.integral(), 3.0);
}

TEST(PidControllerTest, ResetClearsInternalState) {
    PidController controller(wideLimits(2.0, 1.0, 0.5, 0.1));
    controller.update(1.0);
    controller.update(2.0);
    controller.reset();

    EXPECT_DOUBLE_EQ(controller.integral(), 0.0);
    EXPECT_DOUBLE_EQ(controller.output(), 0.0);
    EXPECT_DOUBLE_EQ(controller.terms().proportional, 0.0);

    // The first update after reset must behave exactly like the first update
    // of a new controller (no derivative kick).
    EXPECT_NEAR(controller.update(1.0), 2.0 + 0.1, 1e-12);
}

TEST(PidControllerTest, SetConfigResetsState) {
    PidController controller(wideLimits(1.0, 0.0, 0.0, 0.1));
    controller.update(1.0);

    PidConfig newConfig = wideLimits(5.0, 0.0, 0.0, 0.1);
    controller.setConfig(newConfig);
    EXPECT_DOUBLE_EQ(controller.integral(), 0.0);
    EXPECT_DOUBLE_EQ(controller.config().kp, 5.0);
    EXPECT_DOUBLE_EQ(controller.update(1.0), 5.0);
}

TEST(PidControllerTest, RejectsInvalidConfiguration) {
    PidConfig config;
    config.dt = 0.0;
    EXPECT_THROW(PidController{config}, std::invalid_argument);

    config.dt = 0.1;
    config.uMin = 10.0;
    config.uMax = 0.0;
    EXPECT_THROW(PidController{config}, std::invalid_argument);

    config.uMin = 0.0;
    config.uMax = 10.0;
    config.kp = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(PidController{config}, std::invalid_argument);
}

TEST(PidControllerTest, RejectsNonFiniteError) {
    PidController controller(wideLimits(1.0, 0.0, 0.0, 0.1));
    EXPECT_THROW(controller.update(std::numeric_limits<double>::infinity()),
                 std::invalid_argument);
    EXPECT_THROW(controller.update(std::numeric_limits<double>::quiet_NaN()),
                 std::invalid_argument);
}

TEST(PidControllerTest, ZeroGainsProduceZeroOutput) {
    PidController controller(wideLimits(0.0, 0.0, 0.0, 0.1));
    EXPECT_DOUBLE_EQ(controller.update(5.0), 0.0);
    EXPECT_DOUBLE_EQ(controller.update(-5.0), 0.0);
    EXPECT_FALSE(controller.terms().saturated);
}

} // namespace
