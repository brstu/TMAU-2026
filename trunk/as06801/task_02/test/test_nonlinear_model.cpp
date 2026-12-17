// Тесты модели 2.3: y_{τ+1} = a*y_τ + b*deadzone(u_τ) (в тестах a = 0.8, b = 0.5, delta = 0.3).
#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

#include "NonLinearModels.h"
#include "Simulation.h"
#include "test_utils.hpp"

namespace {

constexpr double kA = 0.8;
constexpr double kB = 0.5;
constexpr double kDelta = 0.3;
constexpr double kEps = 1e-9;

// ------------------------------------------------ граничные значения зоны нечувствительности

struct DeadZoneCase {
    double u;
    double expected;
};

class DeadZoneBoundary : public ::testing::TestWithParam<DeadZoneCase> {};

TEST_P(DeadZoneBoundary, FunctionMatchesDefinition) {
    const auto [u, expected] = GetParam();
    EXPECT_NEAR(DeadZoneModel::deadZone(u, kDelta), expected, 1e-12) << "u = " << u;
}

INSTANTIATE_TEST_SUITE_P(Points, DeadZoneBoundary, ::testing::Values(
    DeadZoneCase{kDelta, 0.0},             // u = delta
    DeadZoneCase{-kDelta, 0.0},            // u = -delta
    DeadZoneCase{0.0, 0.0},
    DeadZoneCase{0.2, 0.0},
    DeadZoneCase{-0.2, 0.0},
    DeadZoneCase{kDelta + 0.001, 0.001},   // сразу за границей
    DeadZoneCase{-kDelta - 0.001, -0.001},
    DeadZoneCase{1.3, 1.0},
    DeadZoneCase{-1.3, -1.0}));

class ModelBoundary : public ::testing::TestWithParam<DeadZoneCase> {};

// При y = 0: y_{τ+1} = b*deadzone(u) = 0.5*deadzone(u).
TEST_P(ModelBoundary, NextStepUsesDeadZone) {
    const auto [u, expected] = GetParam();
    const DeadZoneModel model(kA, kB, kDelta);
    EXPECT_NEAR(model.nextStep(0.0, u), kB * expected, 1e-12) << "u = " << u;
}

INSTANTIATE_TEST_SUITE_P(Points, ModelBoundary, ::testing::Values(
    DeadZoneCase{kDelta, 0.0},
    DeadZoneCase{-kDelta, 0.0},
    DeadZoneCase{0.1, 0.0},
    DeadZoneCase{1.3, 1.0},
    DeadZoneCase{-1.3, -1.0}));

// ------------------------------------------------ значения, посчитанные вручную

TEST(DeadZoneModel, Metadata) {
    const DeadZoneModel model(kA, kB, kDelta);
    EXPECT_EQ(model.id(), "2.3");
    EXPECT_FALSE(model.title().empty());
}

TEST(DeadZoneModel, StepResponseMatchesHandCalculation) {
    const DeadZoneModel model(kA, kB, kDelta);
    // deadzone(1) = 0.7: y1 = 0.35; y2 = 0.8*0.35 + 0.35 = 0.63; y3 = 0.8*0.63 + 0.35 = 0.854
    expectOutputs(simulate(model, InputKind::Step, 3, 0.0, 1.0), {0.0, 0.35, 0.63, 0.854});
}

TEST(DeadZoneModel, ImpulseResponseMatchesHandCalculation) {
    const DeadZoneModel model(kA, kB, kDelta);
    expectOutputs(simulate(model, InputKind::Impulse, 3, 0.0, 1.0), {0.0, 0.35, 0.28, 0.224});
}

TEST(DeadZoneModel, HarmonicResponseMatchesHandCalculation) {
    const DeadZoneModel model(kA, kB, kDelta);
    // sin(0) в зоне: y1 = 0; y2 = 0.5*(sin(1) - 0.3); y3 = 0.8*y2 + 0.5*(sin(2) - 0.3)
    expectOutputs(simulate(model, InputKind::Harmonic, 3, 0.0, 1.0),
                  {0.0, 0.0, 0.27073549240394823, 0.5212371073359994});
}

TEST(DeadZoneModel, InputInsideDeadZoneOnlyDecaysState) {
    const DeadZoneModel model(kA, kB, kDelta);
    EXPECT_NEAR(model.nextStep(1.0, 0.2), 0.8, kEps);
}

TEST(DeadZoneModel, WiderZoneSwallowsLargerInput) {
    const DeadZoneModel narrow(kA, kB, 0.3);
    const DeadZoneModel wide(kA, kB, 0.5);
    EXPECT_NEAR(narrow.nextStep(0.0, 0.4), kB * 0.1, kEps);
    EXPECT_NEAR(wide.nextStep(0.0, 0.4), 0.0, kEps);
}

TEST(DeadZoneModel, InvalidParametersAreRejected) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(DeadZoneModel(kA, kB, -0.1), std::invalid_argument);
    EXPECT_THROW(DeadZoneModel(nan, kB, kDelta), std::invalid_argument);
    EXPECT_THROW(DeadZoneModel(kA, kB, std::numeric_limits<double>::infinity()), std::invalid_argument);
}

// ------------------------------------------------ инварианты

TEST(DeadZoneModel, ZeroInputAndZeroStateStayAtRest) {
    const DeadZoneModel model(kA, kB, kDelta);
    for (const Sample& sample : simulate(model, InputKind::Step, 10, 0.0, 0.0)) {
        EXPECT_DOUBLE_EQ(sample.output, 0.0);
    }
}

class OddSymmetry : public ::testing::TestWithParam<double> {};

// Нечётная симметрия: f(-y, -u) = -f(y, u).
TEST_P(OddSymmetry, ResponseIsOddFunction) {
    const double u = GetParam();
    const DeadZoneModel model(kA, kB, kDelta);
    EXPECT_NEAR(model.nextStep(0.7, u), -model.nextStep(-0.7, -u), kEps);
}

INSTANTIATE_TEST_SUITE_P(Inputs, OddSymmetry, ::testing::Values(0.0, 0.1, 0.3, 0.31, 1.0, 5.0));

}  // namespace
