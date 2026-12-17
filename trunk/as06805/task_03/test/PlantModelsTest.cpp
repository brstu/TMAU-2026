#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "FrictionPlant.h"
#include "LinearPlant.h"
#include "OdePlant.h"

namespace {

using tmau::control::FrictionPlant;
using tmau::control::LinearPlant;
using tmau::control::OdePlant;

TEST(LinearPlantTest, StepSequenceMatchesEquation) {
    LinearPlant plant(0.5, 0.1, 1.0, 1.0);
    EXPECT_DOUBLE_EQ(plant.step(1.0), 1.0);
    EXPECT_DOUBLE_EQ(plant.step(1.0), 1.5);
    EXPECT_DOUBLE_EQ(plant.step(1.0), 1.85);
    EXPECT_NEAR(plant.step(1.0), 2.075, 1e-12);
    EXPECT_NEAR(plant.step(1.0), 2.2225, 1e-12);
}

TEST(LinearPlantTest, ZeroControlDecaysToZero) {
    LinearPlant plant(0.5, 0.1, 1.0, 1.0);
    plant.setState(1.0, 0.5);
    EXPECT_NEAR(plant.step(0.0), 0.55, 1e-12);
    for (int i = 0; i < 50; ++i) {
        plant.step(0.0);
    }
    EXPECT_NEAR(plant.output(), 0.0, 1e-9);
}

TEST(LinearPlantTest, ResetClearsState) {
    LinearPlant plant(0.5, 0.1, 1.0, 1.0);
    plant.setState(3.0, 2.0);
    plant.reset();
    EXPECT_DOUBLE_EQ(plant.output(), 0.0);
    EXPECT_DOUBLE_EQ(plant.step(0.0), 0.0);
}

TEST(LinearPlantTest, PolesAreRootsOfCharacteristicEquation) {
    LinearPlant plant(0.5, 0.1, 1.0);
    const auto poles = plant.poles();
    EXPECT_NEAR(poles.first, 0.6531125, 1e-6);
    EXPECT_NEAR(poles.second, -0.1531125, 1e-6);
}

TEST(LinearPlantTest, DescriptionContainsCoefficients) {
    LinearPlant plant(0.5, 0.1, 1.0);
    EXPECT_NE(plant.description().find("0.5"), std::string::npos);
    EXPECT_NE(plant.description().find("0.1"), std::string::npos);
}

TEST(LinearPlantTest, RejectsInvalidParameters) {
    EXPECT_THROW(LinearPlant(0.5, 0.1, 1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(LinearPlant(std::numeric_limits<double>::quiet_NaN(), 0.1, 1.0),
                 std::invalid_argument);
    LinearPlant plant(0.5, 0.1, 1.0);
    EXPECT_THROW(plant.step(std::numeric_limits<double>::infinity()),
                 std::invalid_argument);
}

TEST(FrictionPlantTest, StaticFrictionIsOddAndBounded) {
    EXPECT_DOUBLE_EQ(FrictionPlant::friction(0.0), 0.0);
    EXPECT_NEAR(FrictionPlant::friction(1.0), 0.6321205588, 1e-10);
    EXPECT_NEAR(FrictionPlant::friction(-1.0), -0.6321205588, 1e-10);
    EXPECT_NEAR(FrictionPlant::friction(10.0), 1.0, 1e-4);
}

TEST(FrictionPlantTest, StepUsesNonlinearity) {
    FrictionPlant plant(0.8, 0.5, 1.0);
    const double first = 0.5 * (1.0 - std::exp(-1.0));
    EXPECT_NEAR(plant.step(1.0), first, 1e-12);
    EXPECT_NEAR(plant.step(1.0), 0.8 * first + first, 1e-12);
}

TEST(FrictionPlantTest, SignSymmetry) {
    FrictionPlant positive(0.8, 0.5);
    FrictionPlant negative(0.8, 0.5);
    EXPECT_NEAR(positive.step(1.0), -negative.step(-1.0), 1e-12);
}

TEST(FrictionPlantTest, ResetAndInitialState) {
    FrictionPlant plant(0.8, 0.5);
    plant.setState(2.0);
    EXPECT_DOUBLE_EQ(plant.output(), 2.0);
    plant.reset();
    EXPECT_DOUBLE_EQ(plant.output(), 0.0);
}

TEST(FrictionPlantTest, RejectsInvalidValues) {
    EXPECT_THROW(FrictionPlant(0.8, 0.5, 0.0), std::invalid_argument);
    EXPECT_THROW(FrictionPlant::friction(std::numeric_limits<double>::quiet_NaN()),
                 std::invalid_argument);
}

TEST(OdePlantTest, EulerStepMatchesManualCalculation) {
    OdePlant plant(0.1, 1.0, 0.1);
    EXPECT_NEAR(plant.step(1.0), 0.1, 1e-12);
    const double expected = 0.1 + 0.1 * (-std::exp(0.1) * 0.1 + 1.0);
    EXPECT_NEAR(plant.step(1.0), expected, 1e-12);
}

TEST(OdePlantTest, DecayAndPole) {
    OdePlant plant(0.1, 1.0, 0.1);
    EXPECT_NEAR(plant.decay(), std::exp(0.1), 1e-12);
    EXPECT_NEAR(plant.pole(), 1.0 - 0.1 * std::exp(0.1), 1e-12);
}

TEST(OdePlantTest, ResetAndInitialState) {
    OdePlant plant(0.1, 1.0, 0.1);
    plant.setState(1.5);
    EXPECT_DOUBLE_EQ(plant.output(), 1.5);
    plant.reset();
    EXPECT_DOUBLE_EQ(plant.output(), 0.0);
}

TEST(OdePlantTest, RejectsInvalidParameters) {
    EXPECT_THROW(OdePlant(0.1, 1.0, 0.0), std::invalid_argument);
    OdePlant plant(0.1, 1.0, 0.1);
    EXPECT_THROW(plant.step(std::numeric_limits<double>::infinity()),
                 std::invalid_argument);
}

}  // namespace
