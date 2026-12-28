#include <gtest/gtest.h>

#include "CubicDiffModel.h"
#include "LinearModel18.h"
#include "SaturationModel.h"

TEST(LinearModel18, CalculatesNextStateFromAllInputs) {
    const LinearModel18 model(0.5, 0.2, 1.0, 0.5);

    // 0.5*1 + 0.2*2 + 1*3 + 0.5*4 = 5.9
    EXPECT_NEAR(model.nextY(1.0, 2.0, 3.0, 4.0), 5.9, 1e-12);
}

TEST(LinearModel18, IgnoresPreviousValuesWhenCoefficientsAreZero) {
    const LinearModel18 model(0.0, 0.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(model.nextY(100.0, -50.0, 25.0, 12.0), 0.0);
}

TEST(LinearModel18, ExposesCharacteristicPolynomial) {
    const LinearModel18 model(0.6, -0.25, 0.4, 0.15);
    const std::vector<double> polynomial = model.characteristicPolynomial();

    ASSERT_EQ(polynomial.size(), 3U);
    EXPECT_DOUBLE_EQ(polynomial[0], 1.0);
    EXPECT_DOUBLE_EQ(polynomial[1], -0.6);
    EXPECT_DOUBLE_EQ(polynomial[2], 0.25);
}

TEST(LinearModel18, ProvidesTitleAndEquation) {
    const LinearModel18 model(0.6, -0.25, 0.4, 0.15);
    EXPECT_NE(model.title().find("1.8"), std::string::npos);
    EXPECT_FALSE(model.characteristicEquation().empty());
}

TEST(SaturationModel, ClampsInputAboveUpperLimit) {
    const SaturationModel model(0.0, 2.0, -1.0, 1.0);
    // u = 10 ограничивается до 1: y = 0*0 + 2*1 = 2
    EXPECT_NEAR(model.nextY(0.0, 0.0, 10.0, 0.0), 2.0, 1e-12);
}

TEST(SaturationModel, ClampsInputBelowLowerLimit) {
    const SaturationModel model(0.0, 2.0, -1.0, 1.0);
    EXPECT_NEAR(model.nextY(0.0, 0.0, -10.0, 0.0), -2.0, 1e-12);
}

TEST(SaturationModel, PassesInputInsideLinearZone) {
    const SaturationModel model(0.5, 2.0, -1.0, 1.0);
    // y = 0.5*2 + 2*0.25 = 1.5
    EXPECT_NEAR(model.nextY(2.0, 0.0, 0.25, 0.0), 1.5, 1e-12);
}

TEST(SaturationModel, SaturateHelper) {
    EXPECT_DOUBLE_EQ(SaturationModel::saturate(5.0, -1.0, 1.0), 1.0);
    EXPECT_DOUBLE_EQ(SaturationModel::saturate(-5.0, -1.0, 1.0), -1.0);
    EXPECT_DOUBLE_EQ(SaturationModel::saturate(0.3, -1.0, 1.0), 0.3);
}

TEST(SaturationModel, HasNoLinearStabilityAnalysis) {
    const SaturationModel model(0.7, 1.0, -1.5, 1.5);
    EXPECT_TRUE(model.characteristicPolynomial().empty());
}

TEST(CubicDiffModel, AppliesEulerStep) {
    // y = 1, dt = 0.1, a = 1, b = 0, u = 0 -> y_next = 1 + 0.1*1 = 1.1
    const CubicDiffModel model(1.0, 0.0, 0.1);
    EXPECT_NEAR(model.nextY(1.0, 1.0, 0.0, 0.0), 1.1, 1e-12);
}

TEST(CubicDiffModel, IncludesControlTerm) {
    // y = 0, dt = 0.5, a = 9, b = 2, u = 3 -> y_next = 0 + 0.5*(0 + 6) = 3
    const CubicDiffModel model(9.0, 2.0, 0.5);
    EXPECT_NEAR(model.nextY(0.0, 0.0, 3.0, 0.0), 3.0, 1e-12);
}

TEST(CubicDiffModel, ExposesParameters) {
    const CubicDiffModel model(-0.05, 0.8, 0.1);
    EXPECT_DOUBLE_EQ(model.a(), -0.05);
    EXPECT_DOUBLE_EQ(model.b(), 0.8);
    EXPECT_DOUBLE_EQ(model.dt(), 0.1);
}
