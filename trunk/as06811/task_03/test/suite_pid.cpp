/**
 * @file suite_pid.cpp
 * @brief Модульные тесты дискретного ПИД-регулятора.
 */

#include <gtest/gtest.h>

#include <stdexcept>

#include "DiscretePid.hpp"

using tmau::as06811::ControlTick;
using tmau::as06811::DiscretePid;
using tmau::as06811::RegulatorConfig;

namespace {

class DiscretePidFixture : public ::testing::Test {
protected:
    RegulatorConfig makeDefaultConfig() {
        RegulatorConfig cfg;
        cfg.kp = 13.0;
        cfg.ki = 12.0;
        cfg.kd = 0.9;
        cfg.dt = 0.1;
        cfg.uMin = -250.0;
        cfg.uMax = 250.0;
        cfg.enableAntiWindup = true;
        return cfg;
    }
};

TEST_F(DiscretePidFixture, ValidatesSettingsOnConstruction) {
    RegulatorConfig badDt = makeDefaultConfig();
    badDt.dt = 0.0;
    EXPECT_THROW(DiscretePid{badDt}, std::invalid_argument);

    RegulatorConfig badBounds = makeDefaultConfig();
    badBounds.uMin = 100.0;
    badBounds.uMax = 50.0;
    EXPECT_THROW(DiscretePid{badBounds}, std::invalid_argument);

    RegulatorConfig badGain = makeDefaultConfig();
    badGain.kp = -1.0;
    EXPECT_THROW(DiscretePid{badGain}, std::invalid_argument);
}

TEST_F(DiscretePidFixture, MapsTimeConstantsToIncrementalCoefficients) {
    DiscretePid pid = DiscretePid::fromTimeParams(4.0, 2.0, 0.5, 0.1);
    EXPECT_NEAR(pid.settings().kp, 4.0, 1e-9);
    EXPECT_NEAR(pid.settings().ki, 2.0, 1e-9);
    EXPECT_NEAR(pid.settings().kd, 2.0, 1e-9);

    // q0 = Kp + Ki*dt + Kd/dt = 4 + 0.2 + 20 = 24.2
    EXPECT_NEAR(pid.coeffQ0(), 24.2, 1e-9);
    // q1 = -(Kp + 2*Kd/dt) = -(4 + 40) = -44.0
    EXPECT_NEAR(pid.coeffQ1(), -44.0, 1e-9);
    // q2 = Kd/dt = 20.0
    EXPECT_NEAR(pid.coeffQ2(), 20.0, 1e-9);

    DiscretePid pOnly = DiscretePid::fromTimeParams(3.0, 0.0, 0.0, 0.2);
    EXPECT_DOUBLE_EQ(pOnly.settings().ki, 0.0);
}

TEST_F(DiscretePidFixture, EnforcesUpperAndLowerAntiWindupClamp) {
    RegulatorConfig cfg;
    cfg.kp = 10.0;
    cfg.ki = 5.0;
    cfg.kd = 0.0;
    cfg.dt = 1.0;
    cfg.uMin = -50.0;
    cfg.uMax = 50.0;
    cfg.enableAntiWindup = true;

    DiscretePid pid(cfg);
    const ControlTick highTick = pid.evaluate(100.0, 0.0);
    EXPECT_TRUE(highTick.clamped);
    EXPECT_DOUBLE_EQ(highTick.signal, 50.0);
    EXPECT_DOUBLE_EQ(highTick.iDelta, 0.0);

    pid.clearState();
    const ControlTick lowTick = pid.evaluate(-100.0, 0.0);
    EXPECT_TRUE(lowTick.clamped);
    EXPECT_DOUBLE_EQ(lowTick.signal, -50.0);
    EXPECT_DOUBLE_EQ(lowTick.iDelta, 0.0);
}

} // namespace
