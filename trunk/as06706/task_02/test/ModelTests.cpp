#include "Models.h"

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <vector>

TEST(Model12Tests, OutputIsZeroBeforeDelayedInputArrives) {
    const Model12Linear model(0.8, 2.0, 2);
    const std::vector<double> y{0.0, 0.0};
    const std::vector<double> u{1.0, 1.0};

    EXPECT_DOUBLE_EQ(model.nextStep(0, y, u, 1.0), 0.0);
    EXPECT_DOUBLE_EQ(model.nextStep(1, y, u, 1.0), 0.0);
}

TEST(Model12Tests, UsesInputDelayedByKSteps) {
    const Model12Linear model(0.5, 2.0, 1);
    const std::vector<double> y{0.0, 0.0, 0.4};
    const std::vector<double> u{1.0, 3.0, 5.0};

    // tau = 1: y(2) = 0.5*0 + 2.0*u(0) = 2.0
    EXPECT_DOUBLE_EQ(model.nextStep(1, y, u, 1.0), 2.0);
    // tau = 2: y(3) = 0.5*0.4 + 2.0*u(1) = 0.2 + 6.0 = 6.2
    EXPECT_DOUBLE_EQ(model.nextStep(2, y, u, 1.0), 6.2);
}

TEST(Model12Tests, StoresCoefficientsAndDelay) {
    const Model12Linear model(0.25, 2.5, 3);

    EXPECT_DOUBLE_EQ(model.coefficientA(), 0.25);
    EXPECT_DOUBLE_EQ(model.coefficientB(), 2.5);
    EXPECT_EQ(model.delay(), 3);
}

TEST(Model12Tests, RejectsNonPositiveDelay) {
    EXPECT_THROW(Model12Linear(0.5, 1.0, 0), std::invalid_argument);
    EXPECT_THROW(Model12Linear(0.5, 1.0, -1), std::invalid_argument);
}

TEST(Model24Tests, CombinesCosineAndLogarithmicTerms) {
    const Model24Nonlinear model(0.8, 0.5);
    const std::vector<double> y{0.2};
    const std::vector<double> u{1.0};

    const double expected = 0.8 * 0.2 * std::cos(0.2) + 0.5 * std::log1p(1.0);
    EXPECT_NEAR(model.nextStep(0, y, u, 1.0), expected, 1e-12);
}

TEST(Model24Tests, UsesAbsoluteValueOfNegativeInput) {
    const Model24Nonlinear model(0.5, 1.0);
    const std::vector<double> y{0.5};
    const std::vector<double> u{-3.0};

    const double expected = 0.5 * 0.5 * std::cos(0.5) + 1.0 * std::log1p(3.0);
    EXPECT_NEAR(model.nextStep(0, y, u, 1.0), expected, 1e-12);
}

TEST(Model24Tests, StoresCoefficients) {
    const Model24Nonlinear model(0.9, 0.3);

    EXPECT_DOUBLE_EQ(model.coefficientA(), 0.9);
    EXPECT_DOUBLE_EQ(model.coefficientB(), 0.3);
}

TEST(Model36Tests, EulerStepWithCubicTerm) {
    const Model36Differential model(-0.1, 2.0);
    const std::vector<double> y{2.0};
    const std::vector<double> u{3.0};

    // y + dt*(a*y^3 + b*u) = 2 + 0.25*(-0.1*8 + 2*3) = 3.3
    EXPECT_NEAR(model.nextStep(0, y, u, 0.25), 3.3, 1e-12);
}

TEST(Model36Tests, EulerStepWithZeroInput) {
    const Model36Differential model(-0.5, 1.0);
    const std::vector<double> y{1.0};
    const std::vector<double> u{0.0};

    // y + 0.1*(-0.5*1 + 0) = 0.95
    EXPECT_DOUBLE_EQ(model.nextStep(0, y, u, 0.1), 0.95);
}

TEST(Model36Tests, StoresCoefficients) {
    const Model36Differential model(-0.2, 3.5);

    EXPECT_DOUBLE_EQ(model.coefficientA(), -0.2);
    EXPECT_DOUBLE_EQ(model.coefficientB(), 3.5);
}

TEST(ModelTests, NamesAndFormulasAreNotEmpty) {
    const Model12Linear linear(0.5, 1.0, 2);
    const Model24Nonlinear nonlinear(0.5, 1.0);
    const Model36Differential differential(-0.1, 1.0);

    EXPECT_FALSE(linear.name().empty());
    EXPECT_FALSE(linear.formula().empty());
    EXPECT_FALSE(nonlinear.name().empty());
    EXPECT_FALSE(nonlinear.formula().empty());
    EXPECT_FALSE(differential.name().empty());
    EXPECT_FALSE(differential.formula().empty());
}
