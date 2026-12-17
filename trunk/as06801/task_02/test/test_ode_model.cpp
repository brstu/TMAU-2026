// Тесты модели 3.5: dy/dt = b*sin(u), метод Эйлера y+ = y + dt*b*sin(u) (по умолчанию b = 1, dt = 0.1).
#include <gtest/gtest.h>
#include <cmath>
#include <string>
#include <vector>
#include "simulator.hpp"
#include "test_utils.hpp"

namespace {

constexpr double kEps = 1e-9;

Params odeParams(double b, double dt) {
    Params p;
    p.v["b"] = b;
    p.v["dt"] = dt;
    return p;
}

TEST(Model35, MetadataAndParameters) {
    const Model35 model{Params{}};
    EXPECT_EQ(model.id(), "3.5");
    const std::vector<std::pair<std::string, double>> expected = {{"b", 1.0}, {"dt", 0.1}};
    EXPECT_EQ(model.params(), expected);
}

// ------------------------------------------------ шаг Эйлера и аналитическое решение

TEST(Model35, SingleEulerStepMatchesHandCalculation) {
    const Model35 model{Params{}};
    const StepData data{{0.0}, {1.0}, 0};
    EXPECT_NEAR(model.nextStep(data.ctx()), 0.1 * std::sin(1.0), kEps);  // 0.0841470985
}

struct EulerCase {
    double amp;
    double b;
    double dt;
};

class EulerVsAnalytic : public ::testing::TestWithParam<EulerCase> {};

// При u = const правая часть постоянна, решение y(t) = y0 + b*sin(u)*t; метод Эйлера даёт его точно.
TEST_P(EulerVsAnalytic, ConstantInputIsIntegratedExactly) {
    const auto [amp, b, dt] = GetParam();
    const Model35 model{odeParams(b, dt)};
    constexpr int n = 50;
    constexpr double y0 = 0.25;
    const auto y = simulate(model, makeInput(Input::Step, n, amp), y0, n);
    for (int t = 0; t <= n; ++t) {
        const double analytic = y0 + b * std::sin(amp) * dt * t;
        EXPECT_NEAR(y[t], analytic, 1e-9) << "tau = " << t;
    }
}

INSTANTIATE_TEST_SUITE_P(Parameters, EulerVsAnalytic, ::testing::Values(
    EulerCase{1.0, 1.0, 0.1},
    EulerCase{0.5, 2.0, 0.01},
    EulerCase{3.0, -1.5, 0.5},
    EulerCase{0.0, 1.0, 0.1}));

// ------------------------------------------------ значения, посчитанные вручную

TEST(Model35, StepResponseMatchesHandCalculation) {
    const Model35 model{Params{}};
    const auto y = simulate(model, makeInput(Input::Step, 3, 1.0), 0.0, 3);
    const std::vector<double> expected = {0.0, 0.08414709848078966, 0.16829419696157932, 0.252441295442369};
    ASSERT_EQ(y.size(), expected.size());
    for (size_t t = 0; t < expected.size(); ++t) EXPECT_NEAR(y[t], expected[t], kEps) << "tau = " << t;
}

TEST(Model35, ImpulseResponseIsConstantAfterFirstStep) {
    const Model35 model{Params{}};
    const auto y = simulate(model, makeInput(Input::Impulse, 3, 1.0), 0.0, 3);
    const std::vector<double> expected = {0.0, 0.08414709848078966, 0.08414709848078966, 0.08414709848078966};
    ASSERT_EQ(y.size(), expected.size());
    for (size_t t = 0; t < expected.size(); ++t) EXPECT_NEAR(y[t], expected[t], kEps) << "tau = " << t;
}

TEST(Model35, SineResponseMatchesHandCalculation) {
    const Model35 model{Params{}};
    const auto y = simulate(model, makeInput(Input::Sine, 3, 1.0), 0.0, 3);
    // y1 = 0.1*sin(sin 0) = 0; y2 = 0.1*sin(sin 1); y3 = y2 + 0.1*sin(sin 2)
    const std::vector<double> expected = {0.0, 0.0, 0.07456241416655579, 0.15346964852384465};
    ASSERT_EQ(y.size(), expected.size());
    for (size_t t = 0; t < expected.size(); ++t) EXPECT_NEAR(y[t], expected[t], kEps) << "tau = " << t;
}

// ------------------------------------------------ инвариант: состояние покоя

TEST(Model35, ZeroInputAndZeroStateStayAtRest) {
    const Model35 model{Params{}};
    const auto y = simulate(model, std::vector<double>(11, 0.0), 0.0, 10);
    for (double value : y) EXPECT_DOUBLE_EQ(value, 0.0);
}

}  // namespace
