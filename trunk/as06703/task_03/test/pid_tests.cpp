#include "pid.h"

#include <gtest/gtest.h>

namespace {

    struct GainCase {
        const char* name;
        double Kp;
        double Ki;
        double Kd;
        double setpoint;
        double measured;
        double expected;
    };

    class PIDProportionalTest : public testing::TestWithParam<GainCase> {};

} // namespace

TEST_P(PIDProportionalTest, FirstStepOutputMatchesProportionalTerm) {
    const GainCase& c = GetParam();
    PIDConfig cfg{ c.Kp, 0.0, 0.0, 0.1, -100.0, 100.0 };
    PIDController pid(cfg);

    const double u = pid.compute(c.setpoint, c.measured);
    EXPECT_NEAR(u, c.expected, 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    PidGains,
    PIDProportionalTest,
    testing::Values(
        GainCase{ "Kp1", 1.0, 0.0, 0.0, 2.0, 1.0, 1.0 },
        GainCase{ "Kp2", 2.0, 0.0, 0.0, 3.0, 1.0, 4.0 },
        GainCase{ "ZeroErr", 5.0, 0.0, 0.0, 1.0, 1.0, 0.0 }
    ),
    [](const testing::TestParamInfo<GainCase>& info) {
        return info.param.name;
    }
);

TEST(PIDControllerTest, SaturationClampsOutput) {
    PIDConfig cfg;
    cfg.Kp = 10.0;
    cfg.Ki = 0.0;
    cfg.Kd = 0.0;
    cfg.dt = 0.1;
    cfg.uMin = 0.0;
    cfg.uMax = 5.0;
    PIDController pid(cfg);

    const double u = pid.compute(1.0, 0.0);
    EXPECT_DOUBLE_EQ(u, 5.0);
}

TEST(PIDControllerTest, AntiWindupPreventsIntegralGrowthWhenSaturated) {
    PIDConfig cfg;
    cfg.Kp = 1.0;
    cfg.Ki = 10.0;
    cfg.Kd = 0.0;
    cfg.dt = 1.0;
    cfg.uMin = 0.0;
    cfg.uMax = 5.0;
    PIDController pid(cfg);

    for (int i = 0; i < 100; ++i) {
        pid.compute(10.0, 0.0); // ошибка положительная, выход в насыщении
    }

    // Ошибка меняет знак: регулятор должен быстро "выйти" из насыщения,
    // а не ждать, пока интеграл размотается с огромного значения.
    const double u = pid.compute(-1.0, 0.0);
    EXPECT_LT(u, 5.0);
}

TEST(PIDControllerTest, DerivativeTermReactsToErrorChange) {
    PIDConfig cfg;
    cfg.Kp = 0.0;
    cfg.Ki = 0.0;
    cfg.Kd = 1.0;
    cfg.dt = 0.5;
    cfg.uMin = -100.0;
    cfg.uMax = 100.0;
    PIDController pid(cfg);

    pid.compute(1.0, 0.0);            // первый шаг, D = 0
    const double u = pid.compute(1.0, 0.0); // e не меняется, D = 0
    EXPECT_NEAR(u, 0.0, 1e-12);

    PIDController pid2(cfg);
    pid2.compute(0.0, 1.0);           // e = -1
    const double u2 = pid2.compute(2.0, 1.0); // e = 1, de = 2, D = 1*2/0.5 = 4
    EXPECT_NEAR(u2, 4.0, 1e-12);
}

TEST(PIDControllerTest, ResetClearsState) {
    PIDConfig cfg;
    cfg.Kp = 1.0;
    cfg.Ki = 1.0;
    cfg.Kd = 0.0;
    cfg.dt = 1.0;
    cfg.uMin = -100.0;
    cfg.uMax = 100.0;
    PIDController pid(cfg);

    pid.compute(1.0, 0.0);
    pid.reset();
    const double u = pid.compute(0.0, 0.0);
    EXPECT_NEAR(u, 0.0, 1e-12);
}