#include "Models.h"

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <vector>

TEST(PlantTests, Model12DelaysInputByConfiguredSteps) {
    const Model12Linear model(0.5, 2.0, 2);
    const std::vector<double> y{0.0, 0.0, 0.4};
    const std::vector<double> u{1.0, 3.0, 5.0};

    // Пока tau < k, запаздывающий вход равен нулю.
    EXPECT_DOUBLE_EQ(model.nextStep(0, y, u, 1.0), 0.0);
    EXPECT_DOUBLE_EQ(model.nextStep(1, y, u, 1.0), 0.0);
    // tau = 2: y(3) = 0.5*0.4 + 2.0*u(0) = 0.2 + 2.0 = 2.2
    EXPECT_DOUBLE_EQ(model.nextStep(2, y, u, 1.0), 2.2);
}

TEST(PlantTests, Model12RejectsNonPositiveDelay) {
    EXPECT_THROW(Model12Linear(0.5, 1.0, 0), std::invalid_argument);
    EXPECT_THROW(Model12Linear(0.5, 1.0, -2), std::invalid_argument);
}

TEST(PlantTests, Model24CombinesCosineAndLogarithm) {
    const Model24Nonlinear model(0.8, 0.5);
    const std::vector<double> y{0.2};
    const std::vector<double> u{-2.0};

    const double expected = 0.8 * 0.2 * std::cos(0.2) + 0.5 * std::log1p(2.0);
    EXPECT_NEAR(model.nextStep(0, y, u, 1.0), expected, 1e-12);
}

TEST(PlantTests, Model36EulerStepWithCubicTerm) {
    const Model36Differential model(-0.1, 2.0);
    const std::vector<double> y{2.0};
    const std::vector<double> u{3.0};

    // y + dt*(a*y^3 + b*u) = 2 + 0.25*(-0.1*8 + 2*3) = 3.3
    EXPECT_NEAR(model.nextStep(0, y, u, 0.25), 3.3, 1e-12);
}

TEST(PlantTests, NamesAndFormulasArePresent) {
    const Model12Linear first(0.8, 1.0, 2);
    const Model24Nonlinear second(0.8, 0.5);
    const Model36Differential third(-0.1, 1.0);

    EXPECT_FALSE(first.name().empty());
    EXPECT_FALSE(first.formula().empty());
    EXPECT_FALSE(second.name().empty());
    EXPECT_FALSE(second.formula().empty());
    EXPECT_FALSE(third.name().empty());
    EXPECT_FALSE(third.formula().empty());
}
