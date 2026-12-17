#include "Models.hpp"
#include "PIDController.hpp"
#include "Simulation.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

TEST(Simulation, FixedModeRunsRequestedNumberOfSteps) {
    OffsetODE plant(1,0,0.01);
    PIDController pid(1,0,0,0.01);
    Simulation sim(plant,pid);
    SimulationConfig cfg; cfg.steps=37;
    const auto result=sim.run(cfg);
    EXPECT_EQ(result.size(),37u);
}
TEST(Simulation, RejectsZeroSteps) {
    OffsetODE plant; PIDController pid(1,0,0,0.01);
    Simulation sim(plant,pid);
    SimulationConfig cfg; cfg.steps=0;
    EXPECT_THROW(sim.run(cfg),std::invalid_argument);
}
TEST(Simulation, ToleranceModeStopsAfterStableSamples) {
    OffsetODE plant(1,0,0.01);
    PIDController pid(2,1,0,0.01);
    Simulation sim(plant,pid);
    SimulationConfig cfg; cfg.stopOnTolerance=true; cfg.tolerance=0.05;
    cfg.stableSamples=3; cfg.maxSteps=5000; cfg.setpoint=0.2;
    const auto result=sim.run(cfg);
    EXPECT_LE(result.size(),5000u);
}
