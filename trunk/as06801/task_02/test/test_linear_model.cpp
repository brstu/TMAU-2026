// Тесты модели 1.1: y_{τ+1} = a*y_τ + b*u_τ (в тестах a = 0.8, b = 0.5, если не указано иное).
#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

#include "LinearModels.h"
#include "Simulation.h"
#include "test_utils.hpp"

namespace {

constexpr double kA = 0.8;
constexpr double kB = 0.5;
constexpr double kEps = 1e-9;

// ------------------------------------------------ значения, посчитанные вручную

TEST(FirstOrderModel, Metadata) {
    const FirstOrderModel model(kA, kB);
    EXPECT_EQ(model.id(), "1.1");
    EXPECT_FALSE(model.title().empty());
}

TEST(FirstOrderModel, SingleStepFromKnownState) {
    const FirstOrderModel model(kA, kB);
    EXPECT_NEAR(model.nextStep(1.0, 2.0), 1.8, kEps);  // 0.8*1 + 0.5*2
}

TEST(FirstOrderModel, StepResponseMatchesHandCalculation) {
    const FirstOrderModel model(kA, kB);
    // y1 = 0.5; y2 = 0.8*0.5 + 0.5 = 0.9; y3 = 0.8*0.9 + 0.5 = 1.22; y4 = 0.8*1.22 + 0.5 = 1.476
    expectOutputs(simulate(model, InputKind::Step, 4, 0.0, 1.0), {0.0, 0.5, 0.9, 1.22, 1.476});
}

TEST(FirstOrderModel, ImpulseResponseMatchesHandCalculation) {
    const FirstOrderModel model(kA, kB);
    // y1 = 0.5 (u0 = 1), дальше u = 0: y_{τ+1} = 0.8*y_τ
    expectOutputs(simulate(model, InputKind::Impulse, 4, 0.0, 1.0), {0.0, 0.5, 0.4, 0.32, 0.256});
}

TEST(FirstOrderModel, HarmonicResponseMatchesHandCalculation) {
    const FirstOrderModel model(kA, kB);
    // y1 = 0.5*sin(0) = 0; y2 = 0.5*sin(1); y3 = 0.8*y2 + 0.5*sin(2)
    expectOutputs(simulate(model, InputKind::Harmonic, 3, 0.0, 1.0),
                  {0.0, 0.0, 0.42073549240394825, 0.7912371073359995});
}

TEST(FirstOrderModel, NonZeroInitialStateDecaysWithoutInput) {
    const FirstOrderModel model(kA, kB);
    expectOutputs(simulate(model, InputKind::Step, 3, 1.0, 0.0), {1.0, 0.8, 0.64, 0.512});
}

TEST(FirstOrderModel, InvalidCoefficientsAreRejected) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(FirstOrderModel(nan, kB), std::invalid_argument);
    EXPECT_THROW(FirstOrderModel(kA, std::numeric_limits<double>::infinity()), std::invalid_argument);
}

// ------------------------------------------------ инвариант: состояние покоя

TEST(FirstOrderModel, ZeroInputAndZeroStateStayAtRest) {
    const FirstOrderModel model(kA, kB);
    for (const Sample& sample : simulate(model, InputKind::Step, 10, 0.0, 0.0)) {
        EXPECT_DOUBLE_EQ(sample.output, 0.0);
    }
}

// ------------------------------------------------ сходимость (параметризованные тесты)

struct ConvergenceCase {
    double a;
    double b;
    double amplitude;
};

class StepConvergence : public ::testing::TestWithParam<ConvergenceCase> {};

// Для устойчивой модели при u = A установившееся значение y* = b*A / (1 - a).
TEST_P(StepConvergence, ApproachesSteadyState) {
    const auto [a, b, amplitude] = GetParam();
    const FirstOrderModel model(a, b);
    const std::vector<Sample> samples = simulate(model, InputKind::Step, 500, 0.0, amplitude);
    ASSERT_EQ(samples.size(), 501u);
    EXPECT_NEAR(samples.back().output, b * amplitude / (1.0 - a), 1e-6);
}

INSTANTIATE_TEST_SUITE_P(StableCoefficients, StepConvergence, ::testing::Values(
    ConvergenceCase{0.8, 0.5, 1.0},
    ConvergenceCase{0.0, 1.0, 3.0},
    ConvergenceCase{0.95, 0.1, 1.0},
    ConvergenceCase{-0.9, 1.0, 2.0},
    ConvergenceCase{0.5, -2.0, 1.5},
    ConvergenceCase{0.8, 0.5, 0.0}));

class StepDivergence : public ::testing::TestWithParam<double> {};

// Для |a| > 1 решение расходится: |y| неограниченно растёт.
TEST_P(StepDivergence, UnstableCoefficientGrowsWithoutBound) {
    const FirstOrderModel model(GetParam(), 1.0);
    const std::vector<Sample> samples = simulate(model, InputKind::Step, 40, 0.0, 1.0);
    EXPECT_GT(std::fabs(samples.back().output), 100.0) << "a = " << GetParam();
}

INSTANTIATE_TEST_SUITE_P(UnstableCoefficients, StepDivergence, ::testing::Values(1.5, -1.5, 2.0));

// ------------------------------------------------ замкнутые формулы для трёх воздействий

struct ClosedFormCase {
    InputKind kind;
    double (*closedForm)(int t, double a, double b);  // y_t при y_0 = 0
};

double stepClosedForm(int t, double a, double b) {
    return b * (1.0 - std::pow(a, t)) / (1.0 - a);
}

double impulseClosedForm(int t, double a, double b) {
    return t == 0 ? 0.0 : b * std::pow(a, t - 1);
}

// y_t = b * sum_{k=0}^{t-1} a^(t-1-k) * sin(k)
double harmonicClosedForm(int t, double a, double b) {
    double sum = 0.0;
    for (int k = 0; k < t; ++k) sum += std::pow(a, t - 1 - k) * std::sin(static_cast<double>(k));
    return b * sum;
}

class ClosedFormResponse : public ::testing::TestWithParam<ClosedFormCase> {};

TEST_P(ClosedFormResponse, SimulationMatchesAnalyticSolution) {
    const auto [kind, closedForm] = GetParam();
    const FirstOrderModel model(kA, kB);
    for (const Sample& sample : simulate(model, kind, 25, 0.0, 1.0)) {
        EXPECT_NEAR(sample.output, closedForm(sample.tau, kA, kB), kEps)
            << inputTag(kind) << ", tau = " << sample.tau;
    }
}

INSTANTIATE_TEST_SUITE_P(AllInputs, ClosedFormResponse, ::testing::Values(
    ClosedFormCase{InputKind::Step, stepClosedForm},
    ClosedFormCase{InputKind::Impulse, impulseClosedForm},
    ClosedFormCase{InputKind::Harmonic, harmonicClosedForm}));

}  // namespace
