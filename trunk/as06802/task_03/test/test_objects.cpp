#include "thermal_objects.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace var17_pid {
namespace {

TEST(ThermalObjectsSuite, MultiDelayLinearPlant17TracksHistory) {
    MultiDelayLinearPlant17 plant(0.5, 2.0, 3.0, 4.0, 0.0);
    EXPECT_DOUBLE_EQ(plant.state(), 0.0);

    // tau = 0: u(0)=1 -> y(1) = 0.5*0 + 2*1 + 3*0 + 4*0 = 2.0
    EXPECT_DOUBLE_EQ(plant.advance(1.0, 1.0), 2.0);
    // tau = 1: u(1)=0 -> y(2) = 0.5*2 + 2*0 + 3*1 + 4*0 = 4.0
    EXPECT_DOUBLE_EQ(plant.advance(0.0, 1.0), 4.0);
    // tau = 2: u(2)=0 -> y(3) = 0.5*4 + 2*0 + 3*0 + 4*1 = 6.0
    EXPECT_DOUBLE_EQ(plant.advance(0.0, 1.0), 6.0);

    plant.initialize(3.5);
    EXPECT_DOUBLE_EQ(plant.state(), 3.5);
    EXPECT_EQ(plant.name().substr(0, 9), "Model 1.7");
}

TEST(ThermalObjectsSuite, QuadraticSinePlant21ComputesNonlinearStep) {
    QuadraticSinePlant21 plant(0.8, 0.1, 2.0, 1.5, 2.0);
    // tau = 0: y0=2, y(-1)=0, u0=1, u(-1)=0 -> y1 = 0.8*2 - 0 + 2*1 + 0 = 3.6
    EXPECT_NEAR(plant.advance(1.0, 0.5), 3.6, 1e-12);

    // tau = 1: y1=3.6, y0=2, u1=0, u0=1 -> y2 = 0.8*3.6 - 0.1*4 + 0 + 1.5*sin(1.0)
    const double expectedY2 = 2.88 - 0.4 + 1.5 * std::sin(1.0);
    EXPECT_NEAR(plant.advance(0.0, 0.5), expectedY2, 1e-12);
    EXPECT_NEAR(plant.state(), expectedY2, 1e-12);

    plant.initialize(0.0);
    EXPECT_DOUBLE_EQ(plant.advance(0.0, 0.5), 0.0);
    EXPECT_EQ(plant.name().substr(0, 9), "Model 2.1");
}

TEST(ThermalObjectsSuite, HarmonicDriveEulerPlant35MatchesAnalyticalSlope) {
    HarmonicDriveEulerPlant35 plant(2.0, 5.0);
    const double dt = 0.25;
    const double uConst = 1.0;
    const double y1 = plant.advance(uConst, dt);
    EXPECT_NEAR(y1, 5.0 + dt * 2.0 * std::sin(uConst), 1e-12);

    plant.initialize(0.0);
    EXPECT_DOUBLE_EQ(plant.advance(0.0, 0.5), 0.0);
    EXPECT_EQ(plant.name().substr(0, 9), "Model 3.5");
}

TEST(ThermalObjectsSuite, ThrowsOnNonFiniteParametersOrBadStep) {
    const double inf = std::numeric_limits<double>::infinity();
    const double nanVal = std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW(MultiDelayLinearPlant17(inf, 1.0, 1.0, 1.0), ObjectStateError);
    EXPECT_THROW(QuadraticSinePlant21(1.0, nanVal, 1.0, 1.0), ObjectStateError);
    EXPECT_THROW(HarmonicDriveEulerPlant35{inf}, ObjectStateError);


    HarmonicDriveEulerPlant35 plant(1.0, 0.0);
    EXPECT_THROW(plant.advance(1.0, 0.0), ObjectStateError);
    EXPECT_THROW(plant.advance(1.0, -0.1), ObjectStateError);
    EXPECT_THROW(plant.advance(nanVal, 0.1), ObjectStateError);
    EXPECT_THROW(plant.initialize(inf), ObjectStateError);
}

} // namespace
} // namespace var17_pid
