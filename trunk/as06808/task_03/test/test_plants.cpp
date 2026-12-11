#include <gtest/gtest.h>

#include "Plants.h"

TEST(LinearPlant, ResetSetsInitialOutput) {
    LinearPlant plant(0.5, 0.2, 1.0, 0.5);
    plant.reset(3.0);
    EXPECT_DOUBLE_EQ(plant.output(), 3.0);
}

TEST(LinearPlant, StepMatchesHandCalculation) {
    LinearPlant plant(0.5, 0.2, 1.0, 0.5);
    plant.reset(1.0);

    // 0.5*1 + 0.2*1 + 1*1 + 0.5*0 = 1.7
    EXPECT_NEAR(plant.step(1.0), 1.7, 1e-12);
    // 0.5*1.7 + 0.2*1 + 1*0 + 0.5*1 = 1.55
    EXPECT_NEAR(plant.step(0.0), 1.55, 1e-12);
}

TEST(LinearPlant, OutputIsUpdatedByStep) {
    LinearPlant plant(0.6, -0.25, 0.4, 0.15);
    plant.reset(0.0);

    const double y = plant.step(1.0);
    EXPECT_DOUBLE_EQ(plant.output(), y);
    EXPECT_NEAR(y, 0.4, 1e-12);
}

TEST(LinearPlant, StaticGainFormula) {
    LinearPlant plant(0.5, 0.2, 1.0, 0.5);
    // (b1 + b2) / (1 - a1 - a2) = 1.5 / 0.3 = 5
    EXPECT_NEAR(plant.staticGain(), 5.0, 1e-12);
}

TEST(LinearPlant, NameIsNotEmpty) {
    LinearPlant plant(0.5, 0.2, 1.0, 0.5);
    EXPECT_FALSE(plant.name().empty());
}

TEST(SaturationPlant, LimitsControlSignal) {
    SaturationPlant plant(0.5, 2.0, -1.0, 1.0);
    plant.reset(1.0);

    // sat(5) = 1 -> 0.5*1 + 2*1 = 2.5
    EXPECT_NEAR(plant.step(5.0), 2.5, 1e-12);
    // sat(-5) = -1 -> 0.5*2.5 - 2 = -0.75
    EXPECT_NEAR(plant.step(-5.0), -0.75, 1e-12);
}

TEST(SaturationPlant, HelperClamps) {
    EXPECT_DOUBLE_EQ(SaturationPlant::saturate(3.0, -1.0, 2.0), 2.0);
    EXPECT_DOUBLE_EQ(SaturationPlant::saturate(-3.0, -1.0, 2.0), -1.0);
    EXPECT_DOUBLE_EQ(SaturationPlant::saturate(0.5, -1.0, 2.0), 0.5);
}

TEST(SaturationPlant, ResetClearsState) {
    SaturationPlant plant(0.5, 2.0, -1.0, 1.0);
    plant.reset(0.0);
    plant.step(1.0);
    plant.reset(0.0);
    EXPECT_DOUBLE_EQ(plant.output(), 0.0);
}

TEST(CubicPlant, EulerStep) {
    CubicPlant plant(1.0, 0.0, 0.1);
    plant.reset(1.0);
    EXPECT_NEAR(plant.step(0.0), 1.1, 1e-12);
    EXPECT_NEAR(plant.step(0.0), 1.1 + 0.1 * 1.1 * 1.1 * 1.1, 1e-12);
}

TEST(CubicPlant, ControlTermIsApplied) {
    CubicPlant plant(0.0, 2.0, 0.5);
    plant.reset(0.0);
    EXPECT_NEAR(plant.step(3.0), 3.0, 1e-12);
}

TEST(CubicPlant, ResetSetsOutput) {
    CubicPlant plant(-0.05, 0.8, 0.1);
    plant.reset(2.0);
    EXPECT_DOUBLE_EQ(plant.output(), 2.0);
}
