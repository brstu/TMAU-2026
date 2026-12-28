#include "Models.h"

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

TEST(PlantTests, Model14FirstStep) {
    const Model14Linear model(0.8, 1.0);
    const std::vector<double> y{0.0};
    const std::vector<double> u{1.0};

    EXPECT_DOUBLE_EQ(model.nextStep(0, y, u, 1.0), 1.0);
}

TEST(PlantTests, Model14UsesPreviousInput) {
    const Model14Linear model(0.8, 1.0);
    const std::vector<double> y{0.0, 1.0};
    const std::vector<double> u{1.0, 0.5};

    EXPECT_DOUBLE_EQ(model.nextStep(1, y, u, 1.0), 0.3);
}

TEST(PlantTests, Model28FirstStep) {
    const Model28Nonlinear model(1.0, 0.2, 0.1);
    const std::vector<double> y{0.2};
    const std::vector<double> u{1.0};

    const double expected = 1.0 * 0.2 * (1.0 - 0.2) + 0.2 * 1.0 + 0.1 * std::sin(0.2);
    EXPECT_NEAR(model.nextStep(0, y, u, 1.0), expected, 1e-12);
}

TEST(PlantTests, Model28UsesPreviousOutput) {
    const Model28Nonlinear model(1.0, 0.2, 0.1);
    const std::vector<double> y{0.2, 0.4};
    const std::vector<double> u{1.0, 0.5};

    const double expected = 1.0 * 0.4 * (1.0 - 0.4) + 0.2 * 0.5 + 0.1 * std::sin(0.1);
    EXPECT_NEAR(model.nextStep(1, y, u, 1.0), expected, 1e-12);
}

TEST(PlantTests, Model32EulerStep) {
    const Model32Differential model(2.0);
    const std::vector<double> y{1.0};
    const std::vector<double> u{0.5};

    EXPECT_DOUBLE_EQ(model.nextStep(0, y, u, 0.25), 1.25);
}

TEST(PlantTests, NamesAndFormulasArePresent) {
    const Model14Linear first(0.8, 1.0);
    const Model28Nonlinear second(1.0, 0.2, 0.1);
    const Model32Differential third(1.0);

    EXPECT_FALSE(first.name().empty());
    EXPECT_FALSE(first.formula().empty());
    EXPECT_FALSE(second.name().empty());
    EXPECT_FALSE(second.formula().empty());
    EXPECT_FALSE(third.name().empty());
    EXPECT_FALSE(third.formula().empty());
}
