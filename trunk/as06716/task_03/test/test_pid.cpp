#include <gtest/gtest.h>

#include <stdexcept>

#include "pid.hpp"


TEST(Pid, ProportionalOnlyGivesKpTimesError) {
    PidController pid({2.0, 0.0, 0.0}, 1.0, -100.0, 100.0);

    EXPECT_DOUBLE_EQ(pid.update(3.0), 6.0);
    EXPECT_DOUBLE_EQ(pid.update(3.0), 6.0);   // du = Kp*(e - e_prev) = 0
    EXPECT_DOUBLE_EQ(pid.update(1.0), 2.0);
}

TEST(Pid, IntegralAccumulatesErrorTimesDt) {
    PidController pid({0.0, 2.0, 0.0}, 0.5, -100.0, 100.0);

    EXPECT_DOUBLE_EQ(pid.update(1.0), 1.0);   // Ki*e*dt = 1
    EXPECT_DOUBLE_EQ(pid.update(1.0), 2.0);
    EXPECT_DOUBLE_EQ(pid.update(1.0), 3.0);
}

TEST(Pid, DerivativeUsesSecondDifference) {
    // Kd = 1, dt = 0.5: du = 2*(e - 2*e1 + e2)
    PidController pid({0.0, 0.0, 1.0}, 0.5, -100.0, 100.0);

    EXPECT_DOUBLE_EQ(pid.update(1.0), 2.0);    // 2*(1 - 0 + 0)
    EXPECT_DOUBLE_EQ(pid.update(1.0), 0.0);    // 2*(1 - 2 + 0) = -2
    EXPECT_DOUBLE_EQ(pid.update(1.0), 0.0);    // 2*(1 - 2 + 1) = 0
}

TEST(Pid, FullFormulaHandCalculated) {
    // Kp = 1, Ki = 2, Kd = 0.5, dt = 0.5
    // k0: e = 4: du = 1*4 + 2*4*0.5 + 1*(4) = 12
    // k1: e = 2: du = 1*(2-4) + 2*2*0.5 + 1*(2 - 8 + 0) = -2 + 2 - 6 = -6
    PidController pid({1.0, 2.0, 0.5}, 0.5, -100.0, 100.0);

    EXPECT_DOUBLE_EQ(pid.update(4.0), 12.0);
    EXPECT_DOUBLE_EQ(pid.update(2.0), 6.0);
}

TEST(Pid, OutputIsClampedToLimits) {
    PidController pid({10.0, 0.0, 0.0}, 1.0, 0.0, 5.0);

    EXPECT_DOUBLE_EQ(pid.update(1.0), 5.0);
    EXPECT_DOUBLE_EQ(pid.update(-1.0), 0.0);
    EXPECT_DOUBLE_EQ(pid.output(), 0.0);
}

TEST(Pid, NoWindupAfterSaturation) {
    // long saturation must not delay the recovery: u starts leaving the limit at once
    PidController pid({0.0, 1.0, 0.0}, 1.0, 0.0, 10.0);
    for (int i = 0; i < 1000; ++i) {
        pid.update(5.0);
    }
    EXPECT_DOUBLE_EQ(pid.output(), 10.0);

    EXPECT_DOUBLE_EQ(pid.update(-1.0), 9.0);
}

TEST(Pid, ResetClearsState) {
    PidController pid({1.0, 1.0, 1.0}, 1.0, -100.0, 100.0);
    pid.update(3.0);
    pid.update(5.0);

    pid.reset();

    EXPECT_DOUBLE_EQ(pid.output(), 0.0);
    EXPECT_DOUBLE_EQ(pid.update(1.0), 3.0);   // 1*1 + 1*1*1 + 1*1
}

TEST(Pid, InvalidArgumentsThrow) {
    EXPECT_THROW(PidController({1.0, 0.0, 0.0}, 0.0, 0.0, 1.0), std::invalid_argument);
    EXPECT_THROW(PidController({1.0, 0.0, 0.0}, -1.0, 0.0, 1.0), std::invalid_argument);
    EXPECT_THROW(PidController({1.0, 0.0, 0.0}, 1.0, 2.0, 1.0), std::invalid_argument);
}

TEST(Pid, DefaultGainsAreDefinedForEveryModel) {
    for (int model = 1; model <= 3; ++model) {
        const PidGains gains = defaultGains(model);
        EXPECT_GT(gains.kp, 0.0);
        EXPECT_GE(gains.ki, 0.0);
        EXPECT_GE(gains.kd, 0.0);
    }
}
