#include <gtest/gtest.h>

#include <cmath>

#include "PidController.h"
#include "Plants.h"
#include "Simulation.h"

TEST(Simulation, ModeAReturnsExactlyRequestedSteps) {
    LinearPlant plant(0.6, -0.25, 0.4, 0.15);
    PidController pid(PidGains{2.0, 0.6, 0.02}, 1.0, -10.0, 10.0);

    SimulationConfig config;
    config.setpoint = 1.0;
    config.maxSteps = 12;

    const SimulationResult result = Simulation::run(plant, pid, config);

    EXPECT_EQ(result.samples.size(), 12U);
    EXPECT_FALSE(result.settled);
    EXPECT_EQ(result.samples.front().tau, 0U);
    EXPECT_EQ(result.samples.back().tau, 11U);
}

TEST(Simulation, SampleContainsSetpointAndError) {
    LinearPlant plant(0.6, -0.25, 0.4, 0.15);
    PidController pid(PidGains{1.0, 0.0, 0.0}, 1.0, -10.0, 10.0);

    SimulationConfig config;
    config.setpoint = 2.0;
    config.maxSteps = 3;

    const SimulationResult result = Simulation::run(plant, pid, config);

    ASSERT_EQ(result.samples.size(), 3U);
    for (const ControlSample& sample : result.samples) {
        EXPECT_DOUBLE_EQ(sample.setpoint, 2.0);
        EXPECT_NEAR(sample.error, sample.setpoint - sample.y, 1e-12);
    }
}

TEST(Simulation, ModeBStopsWhenErrorIsSmall) {
    LinearPlant plant(0.6, -0.25, 0.4, 0.15);
    PidController pid(PidGains{2.0, 0.6, 0.0}, 1.0, -10.0, 10.0);

    SimulationConfig config;
    config.setpoint = 1.0;
    config.maxSteps = 1000;
    config.stopWhenSettled = true;
    config.epsilon = 1e-2;

    const SimulationResult result = Simulation::run(plant, pid, config);

    EXPECT_TRUE(result.settled);
    EXPECT_LT(result.samples.size(), 1000U);
    EXPECT_LE(std::abs(result.finalError), 1e-2);
}

TEST(Simulation, ModeBRespectsStepLimitWhenNotSettled) {
    SaturationPlant plant(0.7, 1.0, -0.5, 0.5);
    PidController pid(PidGains{0.1, 0.0, 0.0}, 1.0, -0.5, 0.5);

    SimulationConfig config;
    config.setpoint = 100.0;  // недостижимо при ограничении входа
    config.maxSteps = 25;
    config.stopWhenSettled = true;
    config.epsilon = 1e-6;

    const SimulationResult result = Simulation::run(plant, pid, config);

    EXPECT_FALSE(result.settled);
    EXPECT_EQ(result.samples.size(), 25U);
}

TEST(Simulation, ZeroStepsProduceEmptyProtocol) {
    LinearPlant plant(0.6, -0.25, 0.4, 0.15);
    PidController pid(PidGains{1.0, 0.0, 0.0}, 1.0, -10.0, 10.0);

    SimulationConfig config;
    config.maxSteps = 0;

    EXPECT_TRUE(Simulation::run(plant, pid, config).samples.empty());
}

TEST(Simulation, InitialOutputIsApplied) {
    LinearPlant plant(0.6, -0.25, 0.4, 0.15);
    PidController pid(PidGains{0.0, 0.0, 0.0}, 1.0, -10.0, 10.0);

    SimulationConfig config;
    config.initialOutput = 5.0;
    config.maxSteps = 1;

    const SimulationResult result = Simulation::run(plant, pid, config);

    ASSERT_EQ(result.samples.size(), 1U);
    // u = 0 -> y = 0.6*5 + (-0.25)*5 = 1.75
    EXPECT_NEAR(result.samples[0].y, 1.75, 1e-12);
}

TEST(Simulation, OvershootIsNonNegative) {
    LinearPlant plant(0.6, -0.25, 0.4, 0.15);
    PidController pid(PidGains{6.0, 2.0, 0.0}, 1.0, -10.0, 10.0);

    SimulationConfig config;
    config.setpoint = 1.0;
    config.maxSteps = 60;

    const SimulationResult result = Simulation::run(plant, pid, config);
    EXPECT_GE(result.overshoot, 0.0);
}

TEST(Simulation, SettlesForLinearPlantWithTunedGains) {
    LinearPlant plant(0.6, -0.25, 0.4, 0.15);
    PidController pid(PidGains{2.0, 0.6, 0.02}, 1.0, -10.0, 10.0);

    SimulationConfig config;
    config.setpoint = 2.0;
    config.maxSteps = 200;

    const SimulationResult result = Simulation::run(plant, pid, config);
    EXPECT_LT(std::abs(result.finalError), 0.01);
}
