#include "dynamic_plants.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace var16_sau {
namespace {

TEST(DynamicPlantsSuite, ThirdOrderDelayPlant16TracksThreeStates) {
    ThirdOrderDelayPlant16 plant(0.5, 0.25, 0.125, 2.0, 0.0);
    EXPECT_DOUBLE_EQ(plant.output(), 0.0);

    // tau = 0: y(1) = 0.5*0 + 0.25*0 + 0.125*0 + 2.0*1 = 2.0
    EXPECT_DOUBLE_EQ(plant.stepForward(1.0, 1.0), 2.0);
    // tau = 1: y(2) = 0.5*2.0 + 0.25*0 + 0.125*0 + 2.0*1 = 3.0
    EXPECT_DOUBLE_EQ(plant.stepForward(1.0, 1.0), 3.0);
    // tau = 2: y(3) = 0.5*3.0 + 0.25*2.0 + 0.125*0 + 2.0*1 = 4.0
    EXPECT_DOUBLE_EQ(plant.stepForward(1.0, 1.0), 4.0);
    // tau = 3: y(4) = 0.5*4.0 + 0.25*3.0 + 0.125*2.0 + 2.0*1 = 5.0
    EXPECT_DOUBLE_EQ(plant.stepForward(1.0, 1.0), 5.0);

    plant.resetState(1.5);
    EXPECT_DOUBLE_EQ(plant.output(), 1.5);
    EXPECT_EQ(plant.title().substr(0, 9), "Model 1.6");
}

TEST(DynamicPlantsSuite, TanhCubicPlant210ComputesNonlinearOutput) {
    TanhCubicPlant210 plant(3.0, 0.5, 1.0);
    const double expected = 3.0 * std::tanh(1.0) + 0.5 * 8.0;
    EXPECT_NEAR(plant.stepForward(2.0, 0.5), expected, 1e-12);
    EXPECT_NEAR(plant.output(), expected, 1e-12);

    plant.resetState(0.0);
    EXPECT_DOUBLE_EQ(plant.stepForward(0.0, 0.5), 0.0);
    EXPECT_EQ(plant.title().substr(0, 10), "Model 2.10");
}

TEST(DynamicPlantsSuite, QuadraticDecayEulerPlant34MatchesEulerFormula) {
    QuadraticDecayEulerPlant34 plant(0.5, 2.0);
    // dy/dt = -0.5*4 + 3.0 = 1.0; y(1) = 2.0 + 0.2 * 1.0 = 2.2
    EXPECT_NEAR(plant.stepForward(3.0, 0.2), 2.2, 1e-12);

    plant.resetState(0.0);
    EXPECT_DOUBLE_EQ(plant.stepForward(0.0, 0.5), 0.0);
    EXPECT_EQ(plant.title().substr(0, 9), "Model 3.4");
}

TEST(DynamicPlantsSuite, RejectsInvalidParametersAndSteps) {
    const double inf = std::numeric_limits<double>::infinity();
    const double nanVal = std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW(ThirdOrderDelayPlant16(inf, 0.1, 0.1, 1.0), ModelDomainException);
    EXPECT_THROW(TanhCubicPlant210(1.0, nanVal), ModelDomainException);
    EXPECT_THROW(QuadraticDecayEulerPlant34{inf}, ModelDomainException);

    QuadraticDecayEulerPlant34 plant(0.1, 1.0);
    EXPECT_THROW(plant.stepForward(1.0, 0.0), ModelDomainException);
    EXPECT_THROW(plant.stepForward(1.0, -0.2), ModelDomainException);
    EXPECT_THROW(plant.stepForward(nanVal, 0.1), ModelDomainException);
    EXPECT_THROW(plant.resetState(inf), ModelDomainException);
}

} // namespace
} // namespace var16_sau
