/**
 * @file simulation_tests.cpp
 * @brief Unit tests for the simulation engine, metrics and tabular output.
 */
#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "csv_writer.hpp"
#include "plant_factory.hpp"
#include "simulation.hpp"

#ifndef TMAU_TEST_RESULTS_DIR
#define TMAU_TEST_RESULTS_DIR "test_results"
#endif

namespace {

using tmau::PidConfig;
using tmau::PidController;
using tmau::SimulationConfig;
using tmau::SimulationMode;
using tmau::SimulationResult;
using tmau::SimulationSample;

/**
 * @brief Test plant that keeps its output constant.
 *
 * It is used to verify the stopping logic independently of the plant dynamics.
 */
class ConstantPlant : public IModel {
public:
    double next_step(double yCurr, double /*yPrev*/, double /*u*/,
                     double /*uPrev*/) override {
        return yCurr;
    }
};

/**
 * @brief Test plant whose output becomes non-finite after the first sample.
 */
class DivergingPlant : public IModel {
public:
    double next_step(double /*yCurr*/, double /*yPrev*/, double /*u*/,
                     double /*uPrev*/) override {
        return std::numeric_limits<double>::infinity();
    }
};

/**
 * @brief Create a controller configuration with wide actuator limits.
 */
PidConfig wideLimits(double kp, double ki, double kd, double dt) {
    PidConfig config;
    config.kp = kp;
    config.ki = ki;
    config.kd = kd;
    config.dt = dt;
    config.uMin = -1000.0;
    config.uMax = 1000.0;
    return config;
}

SimulationSample makeSample(std::size_t step, double time, double setpoint,
                            double y) {
    SimulationSample sample;
    sample.step = step;
    sample.time = time;
    sample.setpoint = setpoint;
    sample.y = y;
    sample.error = setpoint - y;
    sample.u = 0.0;
    return sample;
}

TEST(SimulationTest, FixedModeProducesExactlyNSteps) {
    ConstantPlant plant;
    PidController controller(wideLimits(1.0, 0.0, 0.0, 0.1));

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = 10;
    config.dt = 0.1;
    config.setpoint = 1.0;
    config.initialY = 0.0;

    const SimulationResult result = tmau::runSimulation(plant, controller, config);

    ASSERT_EQ(result.samples.size(), 10u);
    EXPECT_EQ(result.stepsExecuted, 10u);
    EXPECT_FALSE(result.steadyReached);
    EXPECT_DOUBLE_EQ(result.samples.front().time, 0.0);
    EXPECT_DOUBLE_EQ(result.samples.back().time, 0.9);
    for (std::size_t i = 0; i < result.samples.size(); ++i) {
        EXPECT_EQ(result.samples[i].step, i);
    }
}

TEST(SimulationTest, FirstSampleContainsCurrentStateAndControl) {
    ConstantPlant plant;
    PidController controller(wideLimits(2.0, 0.0, 0.0, 0.1));

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = 1;
    config.setpoint = 1.0;
    config.initialY = 0.25;

    const SimulationResult result = tmau::runSimulation(plant, controller, config);
    ASSERT_EQ(result.samples.size(), 1u);

    const SimulationSample& sample = result.samples.front();
    EXPECT_DOUBLE_EQ(sample.setpoint, 1.0);
    EXPECT_DOUBLE_EQ(sample.y, 0.25);
    EXPECT_DOUBLE_EQ(sample.error, 0.75);
    EXPECT_DOUBLE_EQ(sample.u, 1.5);
}

TEST(SimulationTest, SteadyModeStopsAfterWindowInsideBand) {
    ConstantPlant plant;
    PidController controller(wideLimits(1.0, 0.0, 0.0, 0.1));

    SimulationConfig config;
    config.mode = SimulationMode::UntilSteady;
    config.setpoint = 1.0;
    config.initialY = 1.0;
    config.epsilon = 0.01;
    config.steadyWindow = 3;
    config.maxSteps = 100;

    const SimulationResult result = tmau::runSimulation(plant, controller, config);

    EXPECT_TRUE(result.steadyReached);
    EXPECT_EQ(result.stepsExecuted, 3u);
    EXPECT_LE(std::abs(result.finalError), config.epsilon);
}

TEST(SimulationTest, SteadyModeStopsAtSafetyLimit) {
    ConstantPlant plant;
    PidController controller(wideLimits(1.0, 0.0, 0.0, 0.1));

    SimulationConfig config;
    config.mode = SimulationMode::UntilSteady;
    config.setpoint = 10.0;
    config.initialY = 0.0;
    config.epsilon = 0.01;
    config.steadyWindow = 3;
    config.maxSteps = 7;

    const SimulationResult result = tmau::runSimulation(plant, controller, config);

    EXPECT_FALSE(result.steadyReached);
    EXPECT_EQ(result.stepsExecuted, 7u);
    EXPECT_GT(std::abs(result.finalError), config.epsilon);
}

TEST(SimulationTest, StopsGracefullyWhenPlantDiverges) {
    DivergingPlant plant;
    PidController controller(wideLimits(1.0, 0.0, 0.0, 0.1));

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = 5;
    config.setpoint = 1.0;
    config.initialY = 0.0;
    config.dt = 0.1;

    const SimulationResult result = tmau::runSimulation(plant, controller, config);

    EXPECT_TRUE(result.diverged);
    EXPECT_EQ(result.stepsExecuted, 1u);
    ASSERT_EQ(result.samples.size(), 1u);
    EXPECT_DOUBLE_EQ(result.samples.front().y, 0.0);
}

TEST(SimulationTest, PlantInputSaturationIsUsedByAntiWindup) {
    ConstantPlant plant;

    PidConfig pid;
    pid.kp = 0.0;
    pid.ki = 1.0;
    pid.kd = 0.0;
    pid.dt = 1.0;
    pid.uMin = 0.0;
    pid.uMax = 10.0;
    PidController controller(pid);

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = 2;
    config.setpoint = 1.0;
    config.initialY = 0.0;
    config.dt = 1.0;
    config.usePlantInputLimits = true;
    config.plantInputMin = 0.0;
    config.plantInputMax = 0.5;

    const SimulationResult result = tmau::runSimulation(plant, controller, config);

    ASSERT_EQ(result.stepsExecuted, 2u);
    EXPECT_DOUBLE_EQ(result.samples[0].u, 0.5);
    EXPECT_DOUBLE_EQ(result.samples[1].u, 0.5);
    EXPECT_TRUE(result.samples[0].saturated);
    EXPECT_FALSE(result.diverged);
}

TEST(SimulationTest, ClosedLoopConvergesForLinearPlant) {
    const auto plant = tmau::createPlant(tmau::defaultPlantConfig(tmau::PlantType::Linear));
    ASSERT_NE(plant, nullptr);

    PidConfig pid;
    pid.kp = 6.0;
    pid.ki = 2.0;
    pid.kd = 0.1;
    pid.dt = 0.1;
    pid.uMin = 0.0;
    pid.uMax = 10.0;
    PidController controller(pid);

    SimulationConfig config;
    config.mode = SimulationMode::UntilSteady;
    config.setpoint = 1.0;
    config.epsilon = 0.01;
    config.steadyWindow = 5;
    config.maxSteps = 2000;
    config.dt = 0.1;

    const SimulationResult result = tmau::runSimulation(*plant, controller, config);

    EXPECT_TRUE(result.steadyReached);
    EXPECT_LE(std::abs(result.finalError), config.epsilon);
    ASSERT_FALSE(result.samples.empty());
    EXPECT_NEAR(result.samples.back().y, 1.0, 0.02);
}

TEST(SimulationTest, MetricsAreCalculatedCorrectly) {
    SimulationResult result;
    result.mode = SimulationMode::FixedSteps;
    result.samples = {
        makeSample(0, 0.0, 1.0, 0.0),
        makeSample(1, 0.1, 1.0, 1.2),
        makeSample(2, 0.2, 1.0, 0.95),
        makeSample(3, 0.3, 1.0, 1.0),
    };
    result.stepsExecuted = result.samples.size();
    result.finalError = result.samples.back().error;

    const tmau::SimulationMetrics metrics = tmau::computeMetrics(result, 0.1, 0.02);

    EXPECT_DOUBLE_EQ(metrics.maxAbsError, 1.0);
    EXPECT_NEAR(metrics.overshootPercent, 20.0, 1e-12);
    EXPECT_NEAR(metrics.settlingTime, 0.3, 1e-12);
    EXPECT_NEAR(metrics.steadyStateError, 0.0, 1e-12);
    EXPECT_NEAR(metrics.iae, 0.125, 1e-12);
    EXPECT_NEAR(metrics.ise, 0.10425, 1e-12);
}

TEST(SimulationTest, EmptyMetricsHaveNoSettlingTime) {
    SimulationResult result;
    const tmau::SimulationMetrics metrics = tmau::computeMetrics(result, 0.1);
    EXPECT_DOUBLE_EQ(metrics.settlingTime, -1.0);
    EXPECT_DOUBLE_EQ(metrics.maxAbsError, 0.0);
}

TEST(SimulationTest, RejectsInvalidConfiguration) {
    ConstantPlant plant;
    PidController controller(wideLimits(1.0, 0.0, 0.0, 0.1));

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = 0;
    EXPECT_THROW(tmau::runSimulation(plant, controller, config),
                 std::invalid_argument);

    config.mode = SimulationMode::UntilSteady;
    config.steps = 1;
    config.maxSteps = 0;
    EXPECT_THROW(tmau::runSimulation(plant, controller, config),
                 std::invalid_argument);

    config.maxSteps = 10;
    config.epsilon = -1.0;
    EXPECT_THROW(tmau::runSimulation(plant, controller, config),
                 std::invalid_argument);

    config.epsilon = 0.01;
    config.dt = 0.0;
    EXPECT_THROW(tmau::runSimulation(plant, controller, config),
                 std::invalid_argument);
}

TEST(CsvWriterTest, WritesHeaderAndAllRows) {
    ConstantPlant plant;
    PidController controller(wideLimits(1.0, 0.0, 0.0, 0.1));

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = 3;
    config.setpoint = 1.0;
    const SimulationResult result = tmau::runSimulation(plant, controller, config);

    const std::filesystem::path directory =
        std::filesystem::path(TMAU_TEST_RESULTS_DIR) / "csv";
    const std::filesystem::path path = directory / "simulation.csv";
    std::filesystem::remove_all(directory);

    std::string error;
    ASSERT_TRUE(tmau::writeCsv(path.string(), result, &error)) << error;
    ASSERT_TRUE(std::filesystem::exists(path));

    std::ifstream file(path);
    ASSERT_TRUE(file.is_open());

    std::string header;
    std::getline(file, header);
    EXPECT_EQ(header,
              "step,time_s,setpoint,y,error,u,p,i,d,saturated");

    std::size_t rows = 0;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) {
            ++rows;
        }
    }
    EXPECT_EQ(rows, result.samples.size());
}

TEST(CsvWriterTest, WritesTextTable) {
    ConstantPlant plant;
    PidController controller(wideLimits(1.0, 0.0, 0.0, 0.1));

    SimulationConfig config;
    config.mode = SimulationMode::FixedSteps;
    config.steps = 2;
    const SimulationResult result = tmau::runSimulation(plant, controller, config);

    const std::filesystem::path path =
        std::filesystem::path(TMAU_TEST_RESULTS_DIR) / "table.txt";
    std::filesystem::create_directories(path.parent_path());
    std::filesystem::remove(path);

    std::string error;
    ASSERT_TRUE(tmau::writeTextTable(path.string(), result, &error)) << error;

    std::ifstream file(path);
    ASSERT_TRUE(file.is_open());
    std::ostringstream content;
    content << file.rdbuf();
    EXPECT_NE(content.str().find("Шаг"), std::string::npos);
    EXPECT_NE(content.str().find("Задание"), std::string::npos);
}

TEST(CsvWriterTest, ReportsUnwritablePath) {
    const SimulationResult result;
    std::string error;
    EXPECT_FALSE(tmau::writeCsv("", result, &error));
    EXPECT_FALSE(error.empty());
}

} // namespace
