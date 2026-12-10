/**
 * @file test_simulator.cpp
 * @brief Модульные тесты режимов симуляции и экспорта результатов в CSV.
 */

#include <gtest/gtest.h>

#include <cstdio>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>

#include "../src/models.h"
#include "../src/pid_regulator.h"
#include "../src/simulator.h"

TEST(SimulatorTest, FixedStepsMode) {
    LinearModel1_4 plant(0.8, 0.2);
    PidRegulator pid(1.0, 0.1, 0.01, 0.1);
    Simulator sim(plant, pid);

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.maxSteps = 10;
    config.dt = 0.1;
    config.setpoint = 1.0;
    config.initialOutput = 0.0;
    config.tolerance = 0.05;
    config.steadyHoldSteps = 3;

    const auto records = sim.run(config);
    EXPECT_EQ(records.size(), 11u);
    EXPECT_EQ(records.front().step, 0);
    EXPECT_EQ(records.back().step, 10);
    EXPECT_FALSE(sim.steadyStateReached());
}

TEST(SimulatorTest, SteadyToleranceModeStopsWhenErrorIsSmall) {
    DiffModel3_2 plant(0.5);
    PidRegulator pid(2.0, 0.3, 0.02, 0.1);
    Simulator sim(plant, pid);

    SimulationConfig config;
    config.mode = SimulationMode::SteadyTolerance;
    config.maxSteps = 500;
    config.dt = 0.1;
    config.setpoint = 5.0;
    config.initialOutput = 0.0;
    config.tolerance = 0.05;
    config.steadyHoldSteps = 5;

    const auto records = sim.run(config);
    EXPECT_TRUE(sim.steadyStateReached());
    EXPECT_LT(records.size(), 501u);
    EXPECT_GE(records.size(), 6u);
    EXPECT_NEAR(records.back().output, 5.0, 0.05);
    EXPECT_LE(std::abs(records.back().error), 0.05);
}

TEST(SimulatorTest, SteadyToleranceModeRespectsMaxSteps) {
    LinearModel1_4 plant(0.8, 0.2);
    PidRegulator pid(0.0, 0.0, 0.0, 0.1);
    Simulator sim(plant, pid);

    SimulationConfig config;
    config.mode = SimulationMode::SteadyTolerance;
    config.maxSteps = 20;
    config.dt = 0.1;
    config.setpoint = 5.0;
    config.initialOutput = 0.0;
    config.tolerance = 0.001;
    config.steadyHoldSteps = 3;

    const auto records = sim.run(config);
    EXPECT_FALSE(sim.steadyStateReached());
    EXPECT_EQ(records.size(), 21u);
}

TEST(SimulatorTest, ExportToCsvRejectsUnsafePath) {
    LinearModel1_4 plant(0.8, 0.2);
    PidRegulator pid(1.0, 0.0, 0.0, 0.1);
    Simulator sim(plant, pid);

    const std::vector<LoopRecord> records{{0, 0.0, 1.0, 0.0, 1.0, 1.0}};

    EXPECT_FALSE(sim.exportToCsv("", records));
    EXPECT_FALSE(sim.exportToCsv("../escape.csv", records));
    EXPECT_FALSE(sim.exportToCsv("bad\nname.csv", records));
}

TEST(SimulatorTest, ExportToCsvFailsWhenFileCannotBeOpened) {
    LinearModel1_4 plant(0.8, 0.2);
    PidRegulator pid(1.0, 0.0, 0.0, 0.1);
    Simulator sim(plant, pid);

    const std::vector<LoopRecord> records{{0, 0.0, 1.0, 0.0, 1.0, 1.0}};

    EXPECT_FALSE(sim.exportToCsv("no_such_directory/result.csv", records));
}

TEST(SimulatorTest, ExportToCsvWritesHeaderAndRows) {
    LinearModel1_4 plant(0.8, 0.2);
    PidRegulator pid(1.0, 0.0, 0.0, 0.1);
    Simulator sim(plant, pid);

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.maxSteps = 3;
    config.dt = 0.1;
    config.setpoint = 1.0;
    config.initialOutput = 0.0;
    config.tolerance = 0.05;
    config.steadyHoldSteps = 3;

    const auto records = sim.run(config);
    const std::string path = "test_simulation_output.csv";
    ASSERT_TRUE(sim.exportToCsv(path, records));

    std::ifstream input(path);
    ASSERT_TRUE(input.is_open());

    std::string header;
    std::getline(input, header);
    EXPECT_EQ(header, "step,time,setpoint,output,error,control");

    int lineCount = 0;
    std::string line;
    while (std::getline(input, line)) {
        ++lineCount;
    }
    EXPECT_EQ(lineCount, 4);

    input.close();
    std::remove(path.c_str());
}
