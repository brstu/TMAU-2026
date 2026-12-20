#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>
#include <vector>

#include "LinearModels.h"

TEST(LinearModelsTests, Model110ManualStepCalculation) {
    Model1_10 model(0.6, 1.0, 0.5);
    const std::vector<double> expected{1.0, 1.6, 2.46, 2.976, 3.2856};

    for (double target : expected) {
        EXPECT_NEAR(model.nextValue(1.0), target, 1e-9);
    }
}

TEST(LinearModelsTests, Model110DelayedImpulseAndReset) {
    Model1_10 model(0.6, 1.0, 0.5);

    EXPECT_NEAR(model.nextValue(1.0), 1.0, 1e-9);
    EXPECT_NEAR(model.nextValue(0.0), 0.6, 1e-9);
    EXPECT_NEAR(model.nextValue(0.0), 0.86, 1e-9);
    EXPECT_NEAR(model.nextValue(0.0), 0.516, 1e-9);

    model.reset();
    EXPECT_DOUBLE_EQ(model.nextValue(0.0), 0.0);
    EXPECT_NEAR(model.nextValue(1.0), 1.0, 1e-9);
}

TEST(LinearModelsTests, Model110RestStateAndMetadata) {
    Model1_10 model(0.6, 1.0, 0.5);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.nextValue(0.0), 0.0);
    }

    EXPECT_EQ(model.title(), "Модель 1.10");
    EXPECT_EQ(model.csvName(), "Model 1.10");
    EXPECT_FALSE(model.formula().empty());
    EXPECT_TRUE(model.supportsStabilityCheck());
    ASSERT_EQ(model.characteristicRoots().size(), 1u);
    EXPECT_DOUBLE_EQ(model.characteristicRoots()[0].real(), 0.6);
    EXPECT_DOUBLE_EQ(model.a1(), 0.6);
    EXPECT_DOUBLE_EQ(model.b1(), 1.0);
    EXPECT_DOUBLE_EQ(model.b2(), 0.5);
}

TEST(LinearModelsTests, Model11ManualAndSuperposition) {
    Model1_1 mA(0.7, 0.4);
    Model1_1 mB(0.7, 0.4);
    Model1_1 mSum(0.7, 0.4);

    const std::vector<double> u1{1.0, -0.5, 2.0, 0.0};
    const std::vector<double> u2{-0.3, 1.2, 0.5, 1.0};

    for (std::size_t i = 0; i < u1.size(); ++i) {
        EXPECT_NEAR(mA.nextValue(u1[i]) + mB.nextValue(u2[i]), mSum.nextValue(u1[i] + u2[i]), 1e-12);
    }
}

TEST(LinearModelsTests, Model11RestInvariantAndPole) {
    Model1_1 model(-0.85, 2.0);
    for (int i = 0; i < 5; ++i) {
        EXPECT_DOUBLE_EQ(model.nextValue(0.0), 0.0);
    }
    EXPECT_DOUBLE_EQ(model.nextValue(1.0), 2.0);
    model.reset();
    EXPECT_DOUBLE_EQ(model.nextValue(0.0), 0.0);
    EXPECT_TRUE(model.supportsStabilityCheck());
    EXPECT_EQ(model.title(), "Модель 1.1");
    EXPECT_EQ(model.csvName(), "Model 1.1");
    EXPECT_FALSE(model.formula().empty());
    EXPECT_DOUBLE_EQ(model.a(), -0.85);
    EXPECT_DOUBLE_EQ(model.b(), 2.0);
    ASSERT_EQ(model.characteristicRoots().size(), 1u);
    EXPECT_DOUBLE_EQ(model.characteristicRoots()[0].real(), -0.85);
}

TEST(LinearModelsTests, RejectsNonFiniteCoefficients) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(Model1_10(nan, 1.0, 0.5), std::invalid_argument);
    EXPECT_THROW(Model1_1(0.5, nan), std::invalid_argument);
}
