#include <gtest/gtest.h>
#include "pid_controller.h"
#include "models.h"

#include <cmath>
#include <stdexcept>

namespace {
    constexpr double kEps = 1e-9;
    constexpr double kBig = 1e9;

    PIDController::Params simpleParams() {
        PIDController::Params p;
        p.uMin = -kBig;
        p.uMax =  kBig;
        return p;
    }
}  // namespace

TEST(PID, ProportionalOnly) {
    auto p = simpleParams();
    p.kp = 2.0; p.ki = 0.0; p.kd = 0.0; p.dt = 0.1;
    PIDController c(p);
    c.reset();
    EXPECT_NEAR(c.step(10.0, 0.0), 20.0, kEps);
    EXPECT_NEAR(c.step(10.0, 5.0), 10.0, kEps);
}

TEST(PID, IntegralAccumulates) {
    auto p = simpleParams();
    p.kp = 0.0; p.ki = 1.0; p.kd = 0.0; p.dt = 0.1;
    PIDController c(p);
    c.reset();
    c.step(1.0, 0.0);                   // integral = 0.1
    const double u2 = c.step(1.0, 0.0); // integral = 0.2
    EXPECT_NEAR(u2, 0.2, kEps);
}

TEST(PID, DerivativeKicks) {
    auto p = simpleParams();
    p.kp = 0.0; p.ki = 0.0; p.kd = 1.0; p.dt = 0.1;
    PIDController c(p);
    c.reset();
    EXPECT_NEAR(c.step(10.0, 0.0), 0.0, kEps);   // первый шаг: deriv = 0
    EXPECT_NEAR(c.step(10.0, 9.0), -90.0, kEps); // (1-10)/0.1 = -90
}

TEST(PID, OutputClamped) {
    auto p = simpleParams();
    p.kp = 100.0; p.ki = 0.0; p.kd = 0.0;
    p.uMin = -10.0; p.uMax = 10.0;
    PIDController c(p);
    c.reset();
    EXPECT_NEAR(c.step(1.0, 0.0), 10.0, kEps);
    EXPECT_NEAR(c.step(-1.0, 0.0), -10.0, kEps);
}

TEST(PID, AntiWindupBlocksIntegral) {
    auto p = simpleParams();
    p.kp = 1.0; p.ki = 1.0; p.kd = 0.0; p.dt = 0.1;
    p.uMin = -10.0; p.uMax = 10.0;
    PIDController c(p);
    c.reset();
    // Сначала небольшой сигнал, интеграл копится.
    for (int i = 0; i < 5; ++i) c.step(5.0, 0.0);
    // Резко уходим в насыщение — интеграл не должен разгоняться.
    for (int i = 0; i < 200; ++i) c.step(1000.0, 0.0);
    const double u = c.step(1000.0, 0.0);
    EXPECT_NEAR(u, 10.0, kEps);   // всё ещё на верхней границе
}

TEST(PID, ResetClearsState) {
    auto p = simpleParams();
    p.kp = 1.0; p.ki = 1.0; p.kd = 0.1;
    PIDController c(p);
    c.reset();
    for (int i = 0; i < 10; ++i) c.step(10.0, 0.0);
    c.reset();
    EXPECT_NEAR(c.step(0.0, 0.0), 0.0, kEps);
}

TEST(PID, DtMustBePositive) {
    PIDController::Params p;
    p.dt = 0.0;
    EXPECT_THROW(PIDController{p}, std::invalid_argument);
}

// ---------- Замкнутый контур ----------

TEST(PIDClosedLoop, Model15ErrorDecreases) {
    Model15 plant(0.6, 0.2, 0.5, 2);

    PIDController::Params p;
    p.kp = 2.0; p.ki = 0.3; p.kd = 0.0; p.dt = 0.1;
    p.uMin = 0.0; p.uMax = 100.0;
    PIDController c(p);

    plant.reset();
    c.reset();
    double y = 0.0;
    constexpr double setpoint = 10.0;

    for (int i = 0; i < 300; ++i) {
        const double u = c.step(setpoint, y);
        y = plant.step(u);
    }
    EXPECT_LT(std::fabs(setpoint - y), std::fabs(setpoint)); // заметно ближе
}

TEST(PIDClosedLoop, Model39TracksSetpoint) {
    Model39 plant(1.0, 0.1);

    PIDController::Params p;
    p.kp = 5.0; p.ki = 0.0; p.kd = 0.0; p.dt = 0.1;
    p.uMin = -10.0; p.uMax = 10.0;
    PIDController c(p);

    plant.reset();
    c.reset();
    double y = 0.0;
    constexpr double setpoint = 1.0;

    for (int i = 0; i < 2000; ++i) {
        const double u = c.step(setpoint, y);
        y = plant.step(u);
    }
    // Интегратор с P-регулятором: y должен подойти близко к setpoint.
    EXPECT_LT(std::fabs(setpoint - y), 1e-2);
}
