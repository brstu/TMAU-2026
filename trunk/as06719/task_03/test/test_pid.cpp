/**
 * @file test_pid.cpp
 * @brief Модульные тесты ПИД-регулятора.
 */
#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

#include "PidController.h"

namespace {
PidParams makeParams(double kp, double ki, double kd, double dt) {
    PidParams p;
    p.kp = kp;
    p.ki = ki;
    p.kd = kd;
    p.dt = dt;
    return p;
}
} // namespace

TEST(PidController, RejectsNonPositiveTimeStep) {
    EXPECT_THROW(PidController(makeParams(1, 0, 0, 0.0)), std::invalid_argument);
    EXPECT_THROW(PidController(makeParams(1, 0, 0, -0.1)), std::invalid_argument);
}

TEST(PidController, RejectsInvertedLimits) {
    PidParams p = makeParams(1, 0, 0, 1.0);
    p.uMin = 10.0;
    p.uMax = 0.0;
    EXPECT_THROW(PidController{p}, std::invalid_argument);
}

TEST(PidController, ProportionalOnlyFollowsError) {
    PidController pid(makeParams(2.0, 0.0, 0.0, 1.0));
    // Для чисто пропорционального закона u_k = Kp * e_k (скоростная форма телескопируется)
    EXPECT_NEAR(pid.compute(5.0), 10.0, 1e-12);
    EXPECT_NEAR(pid.compute(3.0), 6.0, 1e-12);
    EXPECT_NEAR(pid.compute(-1.0), -2.0, 1e-12);
}

TEST(PidController, IntegralOnlyAccumulatesLinearly) {
    PidController pid(makeParams(0.0, 0.5, 0.0, 0.1));
    // Постоянная ошибка 2: каждый шаг добавляет Ki * e * dt = 0.1
    for (int k = 1; k <= 5; ++k) {
        EXPECT_NEAR(pid.compute(2.0), 0.1 * k, 1e-12);
    }
}

TEST(PidController, DerivativeOnlyReactsToSecondDifference) {
    PidController pid(makeParams(0.0, 0.0, 2.0, 0.5)); // Kd/dt = 4
    EXPECT_NEAR(pid.compute(1.0), 4.0, 1e-12);   // 4*(1 - 0 + 0)
    EXPECT_NEAR(pid.compute(3.0), 8.0, 1e-12);   // +4*(3 - 2*1 + 0) = +4
    EXPECT_NEAR(pid.compute(2.0), -4.0, 1e-12);  // +4*(2 - 2*3 + 1) = -12
}

TEST(PidController, MatchesQCoefficientForm) {
    const double kp = 1.3, ki = 0.4, kd = 0.25, dt = 0.2;
    PidController pid(makeParams(kp, ki, kd, dt));

    const double q0 = kp + ki * dt + kd / dt;
    const double q1 = -kp - 2.0 * kd / dt;
    const double q2 = kd / dt;

    const std::vector<double> errors = {4.0, 3.1, 2.2, 1.0, -0.5, -0.2, 0.3, 0.0};
    double u = 0.0, e1 = 0.0, e2 = 0.0;
    for (double e : errors) {
        u += q0 * e + q1 * e1 + q2 * e2;
        EXPECT_NEAR(pid.compute(e), u, 1e-12);
        e2 = e1;
        e1 = e;
    }
}

TEST(PidController, ClampsOutputToLimits) {
    PidParams p = makeParams(10.0, 0.0, 0.0, 1.0);
    p.uMin = 0.0;
    p.uMax = 100.0;
    PidController pid(p);
    EXPECT_DOUBLE_EQ(pid.compute(50.0), 100.0);   // 500 -> 100
    EXPECT_DOUBLE_EQ(pid.compute(-50.0), 0.0);    // ниже нуля -> 0
}

TEST(PidController, AntiWindupLeavesSaturationImmediately) {
    PidParams p = makeParams(0.0, 1.0, 0.0, 1.0);
    p.uMin = 0.0;
    p.uMax = 10.0;
    PidController pid(p);

    // Долгое насыщение при большой положительной ошибке
    for (int i = 0; i < 100; ++i) pid.compute(5.0);
    EXPECT_DOUBLE_EQ(pid.lastOutput(), 10.0);

    // Ошибка сменила знак: без anti-windup выход остался бы на пределе сотни шагов
    EXPECT_DOUBLE_EQ(pid.compute(-1.0), 9.0);
    EXPECT_DOUBLE_EQ(pid.compute(-1.0), 8.0);
}

TEST(PidController, ResetClearsMemory) {
    PidController pid(makeParams(1.0, 1.0, 1.0, 1.0));
    pid.compute(3.0);
    pid.compute(1.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.lastOutput(), 0.0);

    PidController fresh(makeParams(1.0, 1.0, 1.0, 1.0));
    EXPECT_DOUBLE_EQ(pid.compute(2.0), fresh.compute(2.0));
}

TEST(PidController, ZeroErrorKeepsOutput) {
    PidController pid(makeParams(1.0, 1.0, 1.0, 1.0));
    pid.compute(2.0);
    pid.compute(0.0);
    pid.compute(0.0);
    const double held = pid.compute(0.0);
    EXPECT_DOUBLE_EQ(pid.compute(0.0), held);
}
