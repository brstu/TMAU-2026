// Тесты модели 2.3: y_{t+1} = a*y_t + b*deadzone(u_t) (по умолчанию a = 0.8, b = 0.5, delta = 0.3).
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "simulator.hpp"
#include "test_utils.hpp"

namespace {

constexpr double kEps = 1e-9;
constexpr double kDelta = 0.3;

// ------------------------------------------------ граничные значения зоны нечувствительности

struct DeadZoneCase {
    double u;
    double expected;
};

class DeadZoneBoundary : public ::testing::TestWithParam<DeadZoneCase> {};

TEST_P(DeadZoneBoundary, FunctionMatchesDefinition) {
    const auto [u, expected] = GetParam();
    EXPECT_NEAR(deadZone(u, kDelta), expected, 1e-12) << "u = " << u;
}

INSTANTIATE_TEST_SUITE_P(Points, DeadZoneBoundary, ::testing::Values(
    DeadZoneCase{kDelta, 0.0},            // u = delta
    DeadZoneCase{-kDelta, 0.0},           // u = -delta
    DeadZoneCase{0.0, 0.0},
    DeadZoneCase{0.2, 0.0},
    DeadZoneCase{-0.2, 0.0},
    DeadZoneCase{kDelta + 0.001, 0.001},  // сразу за границей
    DeadZoneCase{-kDelta - 0.001, -0.001},
    DeadZoneCase{1.3, 1.0},
    DeadZoneCase{-1.3, -1.0}));

class Model23Boundary : public ::testing::TestWithParam<DeadZoneCase> {};

// Модель с y = 0: y_{t+1} = b * deadzone(u) = 0.5 * deadzone(u).
TEST_P(Model23Boundary, NextStepUsesDeadZone) {
    const auto [u, expected] = GetParam();
    const Model23 model{Params{}};
    const StepData data{{0.0}, {u}, 0};
    EXPECT_NEAR(model.nextStep(data.ctx()), 0.5 * expected, 1e-12) << "u = " << u;
}

INSTANTIATE_TEST_SUITE_P(Points, Model23Boundary, ::testing::Values(
    DeadZoneCase{kDelta, 0.0},
    DeadZoneCase{-kDelta, 0.0},
    DeadZoneCase{0.1, 0.0},
    DeadZoneCase{1.3, 1.0},
    DeadZoneCase{-1.3, -1.0}));

// ------------------------------------------------ значения, посчитанные вручную

TEST(Model23, MetadataAndParameters) {
    const Model23 model{Params{}};
    EXPECT_EQ(model.id(), "2.3");
    const std::vector<std::pair<std::string, double>> expected = {{"a", 0.8}, {"b", 0.5}, {"delta", 0.3}};
    EXPECT_EQ(model.params(), expected);
}

TEST(Model23, StepResponseMatchesHandCalculation) {
    const Model23 model{Params{}};
    const auto y = simulate(model, makeInput(Input::Step, 3, 1.0), 0.0, 3);
    // deadzone(1) = 0.7: y1 = 0.35; y2 = 0.8*0.35 + 0.35 = 0.63; y3 = 0.8*0.63 + 0.35 = 0.854
    const std::vector<double> expected = {0.0, 0.35, 0.63, 0.854};
    ASSERT_EQ(y.size(), expected.size());
    for (size_t t = 0; t < expected.size(); ++t) EXPECT_NEAR(y[t], expected[t], kEps) << "tau = " << t;
}

TEST(Model23, ImpulseResponseMatchesHandCalculation) {
    const Model23 model{Params{}};
    const auto y = simulate(model, makeInput(Input::Impulse, 3, 1.0), 0.0, 3);
    const std::vector<double> expected = {0.0, 0.35, 0.28, 0.224};
    ASSERT_EQ(y.size(), expected.size());
    for (size_t t = 0; t < expected.size(); ++t) EXPECT_NEAR(y[t], expected[t], kEps) << "tau = " << t;
}

TEST(Model23, SineResponseMatchesHandCalculation) {
    const Model23 model{Params{}};
    const auto y = simulate(model, makeInput(Input::Sine, 3, 1.0), 0.0, 3);
    // sin(0) и sin(1) - 0.3 = 0.5415 дают y2 = 0.27073...; y3 = 0.8*y2 + 0.5*(sin(2) - 0.3)
    const std::vector<double> expected = {0.0, 0.0, 0.27073549240394823, 0.5212371073359994};
    ASSERT_EQ(y.size(), expected.size());
    for (size_t t = 0; t < expected.size(); ++t) EXPECT_NEAR(y[t], expected[t], kEps) << "tau = " << t;
}

TEST(Model23, InputInsideDeadZoneOnlyDecaysState) {
    const Model23 model{Params{}};
    const StepData data{{1.0}, {0.2}, 0};
    EXPECT_NEAR(model.nextStep(data.ctx()), 0.8, kEps);
}

TEST(Model23, DeltaIsTakenFromParams) {
    Params p;
    p.v["delta"] = 0.5;
    const Model23 model{p};
    const StepData inside{{0.0}, {0.4}, 0};
    const StepData outside{{0.0}, {1.0}, 0};
    EXPECT_NEAR(model.nextStep(inside.ctx()), 0.0, kEps);
    EXPECT_NEAR(model.nextStep(outside.ctx()), 0.5 * 0.5, kEps);
}

// ------------------------------------------------ инварианты

TEST(Model23, ZeroInputAndZeroStateStayAtRest) {
    const Model23 model{Params{}};
    const auto y = simulate(model, std::vector<double>(11, 0.0), 0.0, 10);
    for (double value : y) EXPECT_DOUBLE_EQ(value, 0.0);
}

// Нечётная симметрия: f(-y, -u) = -f(y, u).
class Model23Symmetry : public ::testing::TestWithParam<double> {};

TEST_P(Model23Symmetry, ResponseIsOddFunction) {
    const double u = GetParam();
    const Model23 model{Params{}};
    const StepData positive{{0.7}, {u}, 0};
    const StepData negative{{-0.7}, {-u}, 0};
    EXPECT_NEAR(model.nextStep(positive.ctx()), -model.nextStep(negative.ctx()), kEps);
}

INSTANTIATE_TEST_SUITE_P(Inputs, Model23Symmetry, ::testing::Values(0.0, 0.1, 0.3, 0.31, 1.0, 5.0));

}  // namespace
