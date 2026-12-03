#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "PidRegulator.h"

namespace {

using tmau::control::PidConfig;
using tmau::control::PidRegulator;

PidConfig makeConfig(double kp, double ki, double kd,
                     double dt = 1.0,
                     double minimum = 0.0,
                     double maximum = 10.0) {
    PidConfig config;
    config.gains = {kp, ki, kd};
    config.sampleTime = dt;
    config.limits = {minimum, maximum};
    return config;
}

TEST(PidRegulatorTest, FirstStepProportional) {
    PidRegulator regulator(makeConfig(0.5, 0.0, 0.0));
    EXPECT_DOUBLE_EQ(regulator.update(2.0), 1.0);
    EXPECT_FALSE(regulator.saturated());
    EXPECT_DOUBLE_EQ(regulator.output(), 1.0);
}

TEST(PidRegulatorTest, ProportionalKeepsOutputAtConstantError) {
    PidRegulator regulator(makeConfig(0.5, 0.0, 0.0));
    EXPECT_DOUBLE_EQ(regulator.update(2.0), 1.0);
    EXPECT_DOUBLE_EQ(regulator.update(2.0), 1.0);
    EXPECT_DOUBLE_EQ(regulator.update(2.0), 1.0);
}

TEST(PidRegulatorTest, IntegralAccumulates) {
    PidRegulator regulator(makeConfig(0.0, 0.1, 0.0));
    EXPECT_NEAR(regulator.update(2.0), 0.2, 1e-12);
    EXPECT_NEAR(regulator.update(2.0), 0.4, 1e-12);
    EXPECT_NEAR(regulator.update(2.0), 0.6, 1e-12);
}

TEST(PidRegulatorTest, ProportionalIntegralFirstStep) {
    PidRegulator regulator(makeConfig(0.5, 0.1, 0.0));
    EXPECT_NEAR(regulator.update(2.0), 1.2, 1e-12);
}

TEST(PidRegulatorTest, DerivativeKickOnFirstStep) {
    PidRegulator regulator(makeConfig(0.0, 0.0, 0.1));
    EXPECT_NEAR(regulator.update(2.0), 0.2, 1e-12);
    EXPECT_NEAR(regulator.update(2.0), 0.0, 1e-12);
    EXPECT_NEAR(regulator.update(2.0), 0.0, 1e-12);
}

TEST(PidRegulatorTest, OutputIsClampedToUpperLimit) {
    PidRegulator regulator(makeConfig(10.0, 0.0, 0.0, 1.0, 0.0, 5.0));
    EXPECT_DOUBLE_EQ(regulator.update(1.0), 5.0);
    EXPECT_TRUE(regulator.saturated());
    EXPECT_EQ(regulator.saturationCount(), 1u);
}

TEST(PidRegulatorTest, AntiWindupDoesNotAccumulateAtLimit) {
    PidRegulator regulator(makeConfig(10.0, 1.0, 0.0, 1.0, 0.0, 5.0));
    EXPECT_DOUBLE_EQ(regulator.update(1.0), 5.0);
    EXPECT_DOUBLE_EQ(regulator.update(1.0), 5.0);
    EXPECT_EQ(regulator.saturationCount(), 2u);
    // После смены знака ошибки регулятор должен сразу уменьшить сигнал.
    EXPECT_DOUBLE_EQ(regulator.update(0.0), 0.0);
}

TEST(PidRegulatorTest, NegativeLimitsWork) {
    PidRegulator regulator(makeConfig(5.0, 0.0, 0.0, 1.0, -2.0, 2.0));
    EXPECT_DOUBLE_EQ(regulator.update(-1.0), -2.0);
    EXPECT_TRUE(regulator.saturated());
}

TEST(PidRegulatorTest, InitialOutputIsClampedIntoLimits) {
    PidRegulator regulator(makeConfig(1.0, 0.0, 0.0, 1.0, 1.0, 5.0));
    EXPECT_DOUBLE_EQ(regulator.output(), 1.0);
}

TEST(PidRegulatorTest, ResetRestoresInitialState) {
    PidRegulator regulator(makeConfig(0.5, 0.2, 0.02));
    regulator.update(2.0);
    regulator.update(1.0);
    regulator.reset();
    EXPECT_DOUBLE_EQ(regulator.output(), 0.0);
    EXPECT_FALSE(regulator.saturated());
    EXPECT_EQ(regulator.saturationCount(), 0u);
    EXPECT_DOUBLE_EQ(regulator.update(2.0), 1.0 + 0.2 * 2.0 + 0.02 * 2.0);
}

TEST(PidRegulatorTest, RejectsInvalidConfiguration) {
    EXPECT_THROW(PidRegulator(makeConfig(1.0, 0.0, 0.0, 0.0)), std::invalid_argument);
    EXPECT_THROW(PidRegulator(makeConfig(1.0, 0.0, 0.0, 1.0, 5.0, 5.0)),
                 std::invalid_argument);
    PidConfig bad = makeConfig(1.0, 0.0, 0.0);
    bad.gains.kp = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW({ PidRegulator candidate(bad); (void)candidate; },
                 std::invalid_argument);
}

TEST(PidRegulatorTest, RejectsNonFiniteError) {
    PidRegulator regulator(makeConfig(1.0, 0.0, 0.0));
    EXPECT_THROW(regulator.update(std::numeric_limits<double>::infinity()),
                 std::invalid_argument);
}

TEST(PidRegulatorTest, ExposesConfiguration) {
    PidRegulator regulator(makeConfig(0.7, 0.3, 0.05));
    EXPECT_DOUBLE_EQ(regulator.config().gains.kp, 0.7);
    EXPECT_DOUBLE_EQ(regulator.config().gains.ki, 0.3);
    EXPECT_DOUBLE_EQ(regulator.config().gains.kd, 0.05);
    EXPECT_DOUBLE_EQ(regulator.config().sampleTime, 1.0);
}

}  // namespace
