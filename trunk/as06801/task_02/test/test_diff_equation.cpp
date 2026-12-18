// Тесты модели 3.5: dy/dt = b*sin(u), шаг Эйлера y_{τ+1} = y_τ + dt*b*sin(u_τ).
#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "DiffEquations.h"
#include "Simulation.h"
#include "test_utils.hpp"

namespace {

constexpr double kEps = 1e-9;

TEST(SineDriveModel, Metadata) {
    const SineDriveModel model(1.0, 0.1);
    EXPECT_EQ(model.id(), "3.5");
    EXPECT_FALSE(model.title().empty());
}

// ------------------------------------------------ шаг Эйлера и аналитическое решение

TEST(SineDriveModel, SingleEulerStepMatchesHandCalculation) {
    const SineDriveModel model(1.0, 0.1);
    EXPECT_NEAR(model.nextStep(0.0, 1.0), 0.1 * std::sin(1.0), kEps);  // 0.0841470985
    EXPECT_NEAR(model.nextStep(2.0, 0.0), 2.0, kEps);                   // sin(0) = 0: y не меняется
}

struct EulerCase {
    double amplitude;
    double b;
    double dt;
};

class EulerVsAnalytic : public ::testing::TestWithParam<EulerCase> {};

// При u = const правая часть постоянна, решение y(t) = y0 + b*sin(u)*t; метод Эйлера даёт его точно.
TEST_P(EulerVsAnalytic, ConstantInputIsIntegratedExactly) {
    const auto [amplitude, b, dt] = GetParam();
    const SineDriveModel model(b, dt);
    constexpr double y0 = 0.25;
    for (const Sample& sample : simulate(model, InputKind::Step, 50, y0, amplitude)) {
        const double analytic = y0 + b * std::sin(amplitude) * dt * sample.tau;
        EXPECT_NEAR(sample.output, analytic, 1e-9) << "tau = " << sample.tau;
    }
}

INSTANTIATE_TEST_SUITE_P(Parameters, EulerVsAnalytic, ::testing::Values(
    EulerCase{1.0, 1.0, 0.1},
    EulerCase{0.5, 2.0, 0.01},
    EulerCase{3.0, -1.5, 0.5},
    EulerCase{0.0, 1.0, 0.1}));

// ------------------------------------------------ значения, посчитанные вручную

TEST(SineDriveModel, StepResponseMatchesHandCalculation) {
    const SineDriveModel model(1.0, 0.1);
    expectOutputs(simulate(model, InputKind::Step, 3, 0.0, 1.0),
                  {0.0, 0.08414709848078966, 0.16829419696157932, 0.252441295442369});
}

TEST(SineDriveModel, ImpulseResponseIsConstantAfterFirstStep) {
    const SineDriveModel model(1.0, 0.1);
    expectOutputs(simulate(model, InputKind::Impulse, 3, 0.0, 1.0),
                  {0.0, 0.08414709848078966, 0.08414709848078966, 0.08414709848078966});
}

TEST(SineDriveModel, HarmonicResponseMatchesHandCalculation) {
    const SineDriveModel model(1.0, 0.1);
    // y1 = 0.1*sin(sin 0) = 0; y2 = 0.1*sin(sin 1); y3 = y2 + 0.1*sin(sin 2)
    expectOutputs(simulate(model, InputKind::Harmonic, 3, 0.0, 1.0),
                  {0.0, 0.0, 0.07456241416655579, 0.15346964852384465});
}

TEST(SineDriveModel, StepSizeScalesTheIncrement) {
    const SineDriveModel coarse(1.0, 0.2);
    const SineDriveModel fine(1.0, 0.1);
    EXPECT_NEAR(coarse.nextStep(0.0, 1.0), 2.0 * fine.nextStep(0.0, 1.0), kEps);
}

TEST(SineDriveModel, InvalidParametersAreRejected) {
    EXPECT_THROW(SineDriveModel(1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(SineDriveModel(1.0, -0.1), std::invalid_argument);
    EXPECT_THROW(SineDriveModel(std::numeric_limits<double>::quiet_NaN(), 0.1), std::invalid_argument);
    EXPECT_THROW(SineDriveModel(1.0, std::numeric_limits<double>::infinity()), std::invalid_argument);
}

// ------------------------------------------------ инвариант: состояние покоя

TEST(SineDriveModel, ZeroInputAndZeroStateStayAtRest) {
    const SineDriveModel model(1.0, 0.1);
    for (const Sample& sample : simulate(model, InputKind::Step, 10, 0.0, 0.0)) {
        EXPECT_DOUBLE_EQ(sample.output, 0.0);
    }
}

}  // namespace
