#include "Models.h"

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

TEST(Model14Tests, FirstStepWithZeroState) {
    const Model14Linear model(0.8, 1.0);
    const std::vector<double> y{0.0};
    const std::vector<double> u{1.0};

    EXPECT_DOUBLE_EQ(model.nextStep(0, y, u, 1.0), 1.0);
}

TEST(Model14Tests, UsesDifferenceOfInputs) {
    const Model14Linear model(0.8, 1.0);
    const std::vector<double> y{0.0, 1.0};
    const std::vector<double> u{1.0, 0.5};

    EXPECT_DOUBLE_EQ(model.nextStep(1, y, u, 1.0), 0.3);
}

TEST(Model14Tests, NextStepWithZeroInput) {
    const Model14Linear model(0.8, 1.0);
    const std::vector<double> y{0.0, 1.0, 0.3};
    const std::vector<double> u{1.0, 0.5, 0.0};

    EXPECT_DOUBLE_EQ(model.nextStep(2, y, u, 1.0), -0.26);
}

TEST(Model14Tests, StoresCoefficients) {
    const Model14Linear model(0.25, 2.5);

    EXPECT_DOUBLE_EQ(model.coefficientA(), 0.25);
    EXPECT_DOUBLE_EQ(model.coefficientB(), 2.5);
}

TEST(Model28Tests, FirstStepUsesInitialStateAsPreviousValue) {
    const Model28Nonlinear model(1.0, 0.2, 0.1);
    const std::vector<double> y{0.2};
    const std::vector<double> u{1.0};

    const double expected = 1.0 * 0.2 * (1.0 - 0.2) + 0.2 * 1.0 + 0.1 * std::sin(0.2 * 1.0);
    EXPECT_NEAR(model.nextStep(0, y, u, 1.0), expected, 1e-12);
}

TEST(Model28Tests, SecondStepUsesPreviousOutput) {
    const Model28Nonlinear model(1.0, 0.2, 0.1);
    const std::vector<double> y{0.2, 0.4};
    const std::vector<double> u{1.0, 0.5};

    const double expected = 1.0 * 0.4 * (1.0 - 0.4) + 0.2 * 0.5 + 0.1 * std::sin(0.2 * 0.5);
    EXPECT_NEAR(model.nextStep(1, y, u, 1.0), expected, 1e-12);
}

TEST(Model28Tests, StoresCoefficients) {
    const Model28Nonlinear model(0.9, 0.3, 0.05);

    EXPECT_DOUBLE_EQ(model.coefficientA(), 0.9);
    EXPECT_DOUBLE_EQ(model.coefficientB(), 0.3);
    EXPECT_DOUBLE_EQ(model.coefficientC(), 0.05);
}

TEST(Model32Tests, EulerStepWithPositiveInput) {
    const Model32Differential model(1.0);
    const std::vector<double> y{2.0};
    const std::vector<double> u{4.0};

    EXPECT_DOUBLE_EQ(model.nextStep(0, y, u, 0.5), 4.0);
}

TEST(Model32Tests, EulerStepWithNegativeCoefficient) {
    const Model32Differential model(-2.0);
    const std::vector<double> y{1.0};
    const std::vector<double> u{3.0};

    EXPECT_NEAR(model.nextStep(0, y, u, 0.2), -0.2, 1e-12);
}

TEST(Model32Tests, StoresCoefficient) {
    const Model32Differential model(3.5);

    EXPECT_DOUBLE_EQ(model.coefficientB(), 3.5);
}

TEST(ModelTests, NamesAndFormulasAreNotEmpty) {
    const Model14Linear linear(0.8, 1.0);
    const Model28Nonlinear nonlinear(1.0, 0.2, 0.1);
    const Model32Differential differential(1.0);

    EXPECT_FALSE(linear.name().empty());
    EXPECT_FALSE(linear.formula().empty());
    EXPECT_FALSE(nonlinear.name().empty());
    EXPECT_FALSE(nonlinear.formula().empty());
    EXPECT_FALSE(differential.name().empty());
    EXPECT_FALSE(differential.formula().empty());
}
