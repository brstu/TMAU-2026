#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>
#include <vector>

#include "NonLinearModels.h"

TEST(NonLinearModelsTests, Model22SaturationBoundaryUmaxAndUmin) {
    Model2_2 model(0.5, 2.0, -0.5, 0.8);

    // Точно на границах Umax = 0.8 и Umin = -0.5
    EXPECT_DOUBLE_EQ(model.clampInput(0.8), 0.8);
    EXPECT_DOUBLE_EQ(model.clampInput(-0.5), -0.5);
    EXPECT_DOUBLE_EQ(model.clampInput(2.5), 0.8);
    EXPECT_DOUBLE_EQ(model.clampInput(-3.0), -0.5);
    EXPECT_DOUBLE_EQ(model.clampInput(0.25), 0.25);
}

TEST(NonLinearModelsTests, Model22ManualStepTrajectoryAndReset) {
    Model2_2 model(0.5, 2.0, -0.5, 0.8);
    const std::vector<double> expected{1.6, 2.4, 2.8, 3.0, 3.1};

    for (double target : expected) {
        EXPECT_NEAR(model.nextValue(1.0), target, 1e-9);
    }

    model.reset();
    EXPECT_NEAR(model.nextValue(-2.0), -1.0, 1e-9);
}

TEST(NonLinearModelsTests, Model22RestInvariantAndValidation) {
    Model2_2 model(0.5, 2.0, -0.5, 0.8);
    for (int i = 0; i < 6; ++i) {
        EXPECT_DOUBLE_EQ(model.nextValue(0.0), 0.0);
    }

    EXPECT_FALSE(model.supportsStabilityCheck());
    EXPECT_TRUE(model.characteristicRoots().empty());
    EXPECT_EQ(model.title(), "Модель 2.2");
    EXPECT_EQ(model.csvName(), "Model 2.2");
    EXPECT_FALSE(model.formula().empty());
    EXPECT_DOUBLE_EQ(model.a(), 0.5);
    EXPECT_DOUBLE_EQ(model.b(), 2.0);
    EXPECT_DOUBLE_EQ(model.uMin(), -0.5);
    EXPECT_DOUBLE_EQ(model.uMax(), 0.8);

    EXPECT_THROW(Model2_2(0.5, 1.0, 1.0, 0.5), std::invalid_argument);
    EXPECT_THROW(Model2_2(std::numeric_limits<double>::infinity(), 1.0, -1.0, 1.0), std::invalid_argument);
}

TEST(NonLinearModelsTests, Model23DeadZoneBoundaryPlusAndMinusDelta) {
    Model2_3 model(0.5, 2.0, 0.4);

    EXPECT_DOUBLE_EQ(model.applyDeadZone(0.4), 0.0);
    EXPECT_DOUBLE_EQ(model.applyDeadZone(-0.4), 0.0);
    EXPECT_DOUBLE_EQ(model.applyDeadZone(0.0), 0.0);
    EXPECT_NEAR(model.applyDeadZone(0.9), 0.5, 1e-12);
    EXPECT_NEAR(model.applyDeadZone(-0.9), -0.5, 1e-12);
}

TEST(NonLinearModelsTests, Model23DynamicResponseAtBoundaries) {
    Model2_3 model(0.5, 2.0, 0.4);
    EXPECT_DOUBLE_EQ(model.nextValue(0.4), 0.0);
    EXPECT_DOUBLE_EQ(model.nextValue(-0.4), 0.0);
    EXPECT_NEAR(model.nextValue(1.4), 2.0, 1e-9);
    EXPECT_NEAR(model.nextValue(-0.9), 0.0, 1e-9);  // 0.5*2.0 + 2.0*(-0.5) = 0

    model.reset();
    EXPECT_DOUBLE_EQ(model.nextValue(0.0), 0.0);
}

TEST(NonLinearModelsTests, Model23MetadataAndValidation) {
    Model2_3 model(0.3, 1.5, 0.25);
    EXPECT_FALSE(model.supportsStabilityCheck());
    EXPECT_EQ(model.title(), "Модель 2.3");
    EXPECT_EQ(model.csvName(), "Model 2.3");
    EXPECT_FALSE(model.formula().empty());
    EXPECT_DOUBLE_EQ(model.a(), 0.3);
    EXPECT_DOUBLE_EQ(model.b(), 1.5);
    EXPECT_DOUBLE_EQ(model.delta(), 0.25);

    EXPECT_THROW(Model2_3(0.5, 1.0, -0.01), std::invalid_argument);
    EXPECT_THROW(Model2_3(0.5, 1.0, std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
}

TEST(NonLinearModelsTests, Model23RestStateInvariant) {
    Model2_3 model(0.9, 1.0, 0.2);
    for (int i = 0; i < 8; ++i) {
        EXPECT_DOUBLE_EQ(model.nextValue(0.0), 0.0);
    }
}
