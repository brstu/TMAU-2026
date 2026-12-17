/**
 * @file test_pid.cpp
 * @brief Модульные тесты дискретного ПИД-регулятора.
 */
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "PIDController.h"

namespace {

    // ---------- коэффициенты разностного уравнения

    TEST(PidCoefficientsTest, QFromGains) {
        // Kp = 2, Ki = 0.5, Kd = 0.3, dt = 0.1
        // q0 = 2 + 0.05 + 3 = 5.05; q1 = -2 - 6 = -8; q2 = 3
        PIDController pid({ 2.0, 0.5, 0.3 }, 0.1);
        EXPECT_NEAR(pid.q0(), 5.05, 1e-12);
        EXPECT_NEAR(pid.q1(), -8.0, 1e-12);
        EXPECT_NEAR(pid.q2(), 3.0, 1e-12);
        EXPECT_DOUBLE_EQ(pid.dt(), 0.1);
    }

    TEST(PidCoefficientsTest, FromClassicParameters) {
        // K = 2, T = 4, T_D = 0.15: Kp = 2, Ki = K/T = 0.5, Kd = K*T_D = 0.3
        const PIDController pid = PIDController::fromClassic(2.0, 4.0, 0.15, 0.1);
        EXPECT_NEAR(pid.gains().kp, 2.0, 1e-12);
        EXPECT_NEAR(pid.gains().ki, 0.5, 1e-12);
        EXPECT_NEAR(pid.gains().kd, 0.3, 1e-12);
    }

    TEST(PidCoefficientsTest, ClassicWithoutIntegral) {
        // T <= 0 означает T -> бесконечность: интегральной составляющей нет
        const PIDController pid = PIDController::fromClassic(3.0, 0.0, 0.0, 1.0);
        EXPECT_DOUBLE_EQ(pid.gains().ki, 0.0);
        EXPECT_DOUBLE_EQ(pid.gains().kp, 3.0);
    }

    TEST(PidCoefficientsTest, InvalidArgumentsThrow) {
        EXPECT_THROW(PIDController({ 1, 0, 0 }, 0.0), std::invalid_argument);
        EXPECT_THROW(PIDController({ 1, 0, 0 }, -0.1), std::invalid_argument);
        EXPECT_THROW(PIDController({ 1, 0, 0 }, 1.0, 5.0, 1.0), std::invalid_argument);
    }

    // ---------- отдельные составляющие

    struct SequenceCase {
        PidGains gains;
        double dt;
        std::vector<double> errors;
        std::vector<double> expected;
    };

    class PidSequenceTest : public testing::TestWithParam<SequenceCase> {};

    TEST_P(PidSequenceTest, OutputMatchesHandCalculation) {
        const auto& c = GetParam();
        PIDController pid(c.gains, c.dt);
        for (size_t i = 0; i < c.errors.size(); ++i) {
            EXPECT_NEAR(pid.update(c.errors[i]), c.expected[i], 1e-12) << "step " << i;
        }
    }

    INSTANTIATE_TEST_SUITE_P(Components, PidSequenceTest, testing::Values(
        // П: u = Kp*e
        SequenceCase{ { 2, 0, 0 }, 1.0, { 1, 3, -2 }, { 2, 6, -4 } },
        // И: u = Ki*dt*sum(e)
        SequenceCase{ { 0, 0.5, 0 }, 1.0, { 1, 1, 1 }, { 0.5, 1.0, 1.5 } },
        // И с шагом 0.1: 0.5*0.1*(2 + 2 + 4)
        SequenceCase{ { 0, 0.5, 0 }, 0.1, { 2, 2, 4 }, { 0.1, 0.2, 0.4 } },
        // Д: u = Kd/dt*(e_k - e_{k-1}), e_{-1} = 0
        SequenceCase{ { 0, 0, 1 }, 1.0, { 1, 1, 4 }, { 1, 0, 3 } },
        // ПИД: Kp=1, Ki=1, Kd=1, dt=1; e = 1, 2
        // u0 = 1 + 1 + 1 = 3; u1 = 2 + (1+2) + (2-1) = 6
        SequenceCase{ { 1, 1, 1 }, 1.0, { 1, 2 }, { 3, 6 } }
    ), [](const auto& info) { return "case" + std::to_string(info.index); });

    // ---------- эквивалентность позиционной форме

    class PidPositionalTest : public testing::TestWithParam<PidGains> {};

    TEST_P(PidPositionalTest, IncrementalEqualsPositional) {
        const PidGains g = GetParam();
        const double dt = 0.2;
        PIDController pid(g, dt);
        const std::vector<double> errors = { 5.0, 3.5, 1.0, -0.4, -1.2, 0.3, 0.8, 0.1 };
        double sum = 0.0;
        double previous = 0.0;
        for (double e : errors) {
            sum += e;
            const double positional = g.kp * e + g.ki * dt * sum + g.kd / dt * (e - previous);
            EXPECT_NEAR(pid.update(e), positional, 1e-9);
            previous = e;
        }
    }

    INSTANTIATE_TEST_SUITE_P(Gains, PidPositionalTest, testing::Values(
        PidGains{ 1.0, 0.0, 0.0 }, PidGains{ 0.0, 2.0, 0.0 }, PidGains{ 0.0, 0.0, 0.5 },
        PidGains{ 0.7, 0.1, 0.1 }, PidGains{ 5.0, 2.0, 0.5 }, PidGains{ 3.0, 4.0, 0.02 }
    ), [](const auto& info) { return "case" + std::to_string(info.index); });

    // ---------- ограничение сигнала и anti-windup

    TEST(PidSaturationTest, OutputIsClamped) {
        PIDController pid({ 10, 0, 0 }, 1.0, 0.0, 5.0);
        EXPECT_DOUBLE_EQ(pid.update(1.0), 5.0);
        EXPECT_TRUE(pid.saturated());
        EXPECT_DOUBLE_EQ(pid.update(-1.0), 0.0);
        EXPECT_TRUE(pid.saturated());
        // алгоритм скорости: u = 0 + 10*(-0.5 - (-1)) = 5, ровно на пределе
        EXPECT_DOUBLE_EQ(pid.update(-0.5), 5.0);
        EXPECT_FALSE(pid.saturated());
    }

    TEST(PidSaturationTest, IntegralDoesNotWindUp) {
        // И-регулятор, предел 10. Ошибка 5 держится 10 тактов: без ограничения
        // интеграл дошёл бы до 50. После смены знака ошибки выход сразу
        // уменьшается от предела: 10 - 1 = 9.
        PIDController pid({ 0, 1, 0 }, 1.0, 0.0, 10.0);
        for (int i = 0; i < 10; ++i) {
            pid.update(5.0);
        }
        EXPECT_DOUBLE_EQ(pid.output(), 10.0);
        EXPECT_DOUBLE_EQ(pid.update(-1.0), 9.0);
    }

    TEST(PidSaturationTest, LimitsAreStored) {
        PIDController pid({ 1, 0, 0 }, 1.0, -2.0, 3.0);
        EXPECT_DOUBLE_EQ(pid.uMin(), -2.0);
        EXPECT_DOUBLE_EQ(pid.uMax(), 3.0);
    }

    TEST(PidResetTest, ResetClearsMemory) {
        PIDController pid({ 1, 1, 1 }, 1.0);
        pid.update(4.0);
        pid.update(2.0);
        pid.reset();
        EXPECT_DOUBLE_EQ(pid.output(), 0.0);
        EXPECT_DOUBLE_EQ(pid.update(1.0), 3.0); // как первый такт
    }

    TEST(PidResetTest, InitialOutputIsClamped) {
        PIDController pid({ 1, 0, 0 }, 1.0, 0.0, 10.0);
        pid.reset(25.0);
        EXPECT_DOUBLE_EQ(pid.output(), 10.0);
        pid.reset(4.0);
        EXPECT_DOUBLE_EQ(pid.output(), 4.0);
        // нулевая ошибка: приращение 0, выход остаётся 4
        EXPECT_DOUBLE_EQ(pid.update(0.0), 4.0);
    }

} // namespace
