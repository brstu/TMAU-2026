// Тесты модели 1.1: y_{t+1} = a*y_t + b*u_t (по умолчанию a = 0.8, b = 0.5).
#include <gtest/gtest.h>
#include <cmath>
#include <string>
#include <vector>
#include "simulator.hpp"
#include "test_utils.hpp"

namespace {

constexpr double kEps = 1e-9;

Params coefficients(double a, double b) {
    Params p;
    p.v["a"] = a;
    p.v["b"] = b;
    return p;
}

// ------------------------------------------------ значения, посчитанные вручную

TEST(Model11, MetadataAndParameters) {
    const Model11 model{Params{}};
    EXPECT_EQ(model.id(), "1.1");
    const std::vector<std::pair<std::string, double>> expected = {{"a", 0.8}, {"b", 0.5}};
    EXPECT_EQ(model.params(), expected);
}

TEST(Model11, SingleStepFromKnownState) {
    const Model11 model{Params{}};
    const StepData data{{1.0}, {2.0}, 0};
    EXPECT_NEAR(model.nextStep(data.ctx()), 0.8 * 1.0 + 0.5 * 2.0, kEps);  // 1.8
}

TEST(Model11, StepResponseMatchesHandCalculation) {
    const Model11 model{Params{}};
    const auto y = simulate(model, makeInput(Input::Step, 4, 1.0), 0.0, 4);
    // y1 = 0.5; y2 = 0.8*0.5 + 0.5 = 0.9; y3 = 0.8*0.9 + 0.5 = 1.22; y4 = 0.8*1.22 + 0.5 = 1.476
    const std::vector<double> expected = {0.0, 0.5, 0.9, 1.22, 1.476};
    ASSERT_EQ(y.size(), expected.size());
    for (size_t t = 0; t < expected.size(); ++t) EXPECT_NEAR(y[t], expected[t], kEps) << "tau = " << t;
}

TEST(Model11, ImpulseResponseMatchesHandCalculation) {
    const Model11 model{Params{}};
    const auto y = simulate(model, makeInput(Input::Impulse, 4, 1.0), 0.0, 4);
    // y1 = 0.5 (u0 = 1), дальше u = 0: y_{t+1} = 0.8*y_t
    const std::vector<double> expected = {0.0, 0.5, 0.4, 0.32, 0.256};
    ASSERT_EQ(y.size(), expected.size());
    for (size_t t = 0; t < expected.size(); ++t) EXPECT_NEAR(y[t], expected[t], kEps) << "tau = " << t;
}

TEST(Model11, SineResponseMatchesHandCalculation) {
    const Model11 model{Params{}};
    const auto y = simulate(model, makeInput(Input::Sine, 3, 1.0), 0.0, 3);
    // y1 = 0.5*sin(0) = 0; y2 = 0.5*sin(1); y3 = 0.8*y2 + 0.5*sin(2)
    const std::vector<double> expected = {0.0, 0.0, 0.42073549240394825, 0.7912371073359995};
    ASSERT_EQ(y.size(), expected.size());
    for (size_t t = 0; t < expected.size(); ++t) EXPECT_NEAR(y[t], expected[t], kEps) << "tau = " << t;
}

TEST(Model11, NonZeroInitialStateDecaysWithoutInput) {
    const Model11 model{Params{}};
    const auto y = simulate(model, std::vector<double>(4, 0.0), 1.0, 3);
    const std::vector<double> expected = {1.0, 0.8, 0.64, 0.512};
    for (size_t t = 0; t < expected.size(); ++t) EXPECT_NEAR(y[t], expected[t], kEps) << "tau = " << t;
}

TEST(Model11, CoefficientsAreTakenFromParams) {
    const Model11 model{coefficients(0.5, 2.0)};
    const StepData data{{0.0}, {1.0}, 0};
    EXPECT_NEAR(model.nextStep(data.ctx()), 2.0, kEps);  // 0.5*0 + 2*1
}

// ------------------------------------------------ инвариант: состояние покоя

TEST(Model11, ZeroInputAndZeroStateStayAtRest) {
    const Model11 model{Params{}};
    const auto y = simulate(model, std::vector<double>(11, 0.0), 0.0, 10);
    for (double value : y) EXPECT_DOUBLE_EQ(value, 0.0);
}

// ------------------------------------------------ сходимость (параметризованные тесты)

struct ConvergenceCase {
    double a;
    double b;
    double amp;
};

class StepConvergence : public ::testing::TestWithParam<ConvergenceCase> {};

// Для устойчивой модели 1.1 при u = amp установившееся значение y* = b*amp / (1 - a).
TEST_P(StepConvergence, ApproachesSteadyState) {
    const auto [a, b, amp] = GetParam();
    const Model11 model{coefficients(a, b)};
    constexpr int n = 500;
    const auto y = simulate(model, makeInput(Input::Step, n, amp), 0.0, n);
    ASSERT_EQ(y.size(), static_cast<size_t>(n) + 1);
    EXPECT_NEAR(y.back(), b * amp / (1.0 - a), 1e-6);
}

INSTANTIATE_TEST_SUITE_P(StableCoefficients, StepConvergence, ::testing::Values(
    ConvergenceCase{0.8, 0.5, 1.0},
    ConvergenceCase{0.0, 1.0, 3.0},
    ConvergenceCase{0.95, 0.1, 1.0},
    ConvergenceCase{-0.9, 1.0, 2.0},
    ConvergenceCase{0.5, -2.0, 1.5},
    ConvergenceCase{0.8, 0.5, 0.0}));

// Для неустойчивой модели решение расходится: |y| растёт.
class StepDivergence : public ::testing::TestWithParam<double> {};

TEST_P(StepDivergence, UnstableCoefficientGrowsWithoutBound) {
    const Model11 model{coefficients(GetParam(), 1.0)};
    constexpr int n = 40;
    const auto y = simulate(model, makeInput(Input::Step, n, 1.0), 0.0, n);
    EXPECT_GT(std::fabs(y.back()), 100.0) << "a = " << GetParam();
}

INSTANTIATE_TEST_SUITE_P(UnstableCoefficients, StepDivergence, ::testing::Values(1.5, -1.5, 2.0));

// ------------------------------------------------ замкнутые формулы для трёх воздействий

struct ClosedFormCase {
    Input input;
    // y_t для модели 1.1 при y_0 = 0, a, b = 0.8, 0.5 (аргументы: t, a, b)
    double (*closedForm)(int, double, double);
};

double stepClosedForm(int t, double a, double b) { return b * (1.0 - std::pow(a, t)) / (1.0 - a); }
double impulseClosedForm(int t, double a, double b) { return t == 0 ? 0.0 : b * std::pow(a, t - 1); }
double sineClosedForm(int t, double a, double b) {
    double sum = 0;  // y_t = b * sum_{k=0}^{t-1} a^(t-1-k) * sin(k)
    for (int k = 0; k < t; ++k) sum += std::pow(a, t - 1 - k) * std::sin(static_cast<double>(k));
    return b * sum;
}

class ClosedFormResponse : public ::testing::TestWithParam<ClosedFormCase> {};

TEST_P(ClosedFormResponse, SimulationMatchesAnalyticSolution) {
    const auto [input, closedForm] = GetParam();
    const Model11 model{Params{}};
    constexpr int n = 25;
    const auto y = simulate(model, makeInput(input, n, 1.0), 0.0, n);
    for (int t = 0; t <= n; ++t) {
        EXPECT_NEAR(y[t], closedForm(t, 0.8, 0.5), 1e-9) << inputName(input) << ", tau = " << t;
    }
}

INSTANTIATE_TEST_SUITE_P(AllInputs, ClosedFormResponse, ::testing::Values(
    ClosedFormCase{Input::Step, stepClosedForm},
    ClosedFormCase{Input::Impulse, impulseClosedForm},
    ClosedFormCase{Input::Sine, sineClosedForm}));

}  // namespace
