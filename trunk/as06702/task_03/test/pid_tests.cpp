#include "csv_writer.h"
#include "model.h"
#include "pid_controller.h"
#include "simulator.h"

#include <gtest/gtest.h>
#include <cstdio>
#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

TEST(LinearModel12Test, CalculatesValueWithInputDelay) {
    LinearModel12 model(0.5, 2.0, 1);
    EXPECT_DOUBLE_EQ(model.nextStep(1, {4.0, 2.0}, {3.0, 5.0}, 0.1), 7.0);
}

TEST(NonlinearModel26Test, CalculatesPolynomialValue) {
    NonlinearModel26 model(0.1, 0.2, 0.5);
    EXPECT_DOUBLE_EQ(model.nextStep(1, {1.0, 2.0}, {0.0, 2.0}, 0.1), 2.6);
}

TEST(DifferentialModel310Test, PerformsEulerIntegrationStep) {
    DifferentialModel310 model(0.5, 0.2);
    EXPECT_DOUBLE_EQ(model.nextStep(0, {2.0}, {0.4}, 0.1), 1.96);
}

TEST(PidControllerTest, CalculatesProportionalControl) {
    PidController pid({2.0, 0.0, 0.0, 0.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.calculate(10.0, 5.0, 1.0), 10.0);
}

TEST(PidControllerTest, AccumulatesIntegralError) {
    PidController pid({0.0, 1.0, 0.0, 0.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.calculate(2.0, 0.0, 0.5), 1.0);
    EXPECT_DOUBLE_EQ(pid.calculate(2.0, 0.0, 0.5), 2.0);
}

TEST(PidControllerTest, CalculatesDerivativeComponent) {
    PidController pid({0.0, 0.0, 1.0, -100.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.calculate(5.0, 0.0, 1.0), 0.0);
    EXPECT_DOUBLE_EQ(pid.calculate(3.0, 0.0, 1.0), -2.0);
}

TEST(PidControllerTest, LimitsOutputToActuatorRange) {
    PidController pid({10.0, 0.0, 0.0, 0.0, 50.0});
    EXPECT_DOUBLE_EQ(pid.calculate(100.0, 0.0, 1.0), 50.0);
    EXPECT_DOUBLE_EQ(pid.calculate(-10.0, 0.0, 1.0), 0.0);
}

TEST(PidControllerTest, ResetClearsAccumulatedState) {
    PidController pid({0.0, 1.0, 0.0, 0.0, 100.0});
    pid.calculate(2.0, 0.0, 1.0);
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.calculate(2.0, 0.0, 1.0), 2.0);
}

TEST(SimulatorTest, FixedModeReturnsInitialSampleAndRequestedSteps) {
    DifferentialModel310 model(0.5, 0.2);
    PidController pid({1.0, 0.1, 0.0, 0.0, 100.0});
    SimulationOptions options;
    options.steps = 20;
    options.setpoint = 10.0;
    const auto samples = Simulator().run(model, pid, options);
    ASSERT_EQ(samples.size(), 21U);
    EXPECT_EQ(samples.front().tau, 0U);
    EXPECT_EQ(samples.back().tau, 20U);
}

TEST(SimulatorTest, StoresInitialOutputAndError) {
    DifferentialModel310 model(0.5, 0.2);
    PidController pid({1.0, 0.1, 0.0, 0.0, 100.0});
    SimulationOptions options;
    options.steps = 3;
    options.initialY = 4.0;
    options.setpoint = 10.0;
    const auto samples = Simulator().run(model, pid, options);
    ASSERT_FALSE(samples.empty());
    EXPECT_DOUBLE_EQ(samples.front().output, 4.0);
    EXPECT_DOUBLE_EQ(samples.front().error, 6.0);
}

TEST(SimulatorTest, StopsWhenToleranceIsReached) {
    DifferentialModel310 model(1.0, 0.0);
    PidController pid({5.0, 1.0, 0.0, 0.0, 100.0});
    SimulationOptions options;
    options.stopOnTolerance = true;
    options.setpoint = 1.0;
    options.dt = 0.1;
    options.tolerance = 0.05;
    options.maximumSteps = 1000;
    const auto samples = Simulator().run(model, pid, options);
    ASSERT_FALSE(samples.empty());
    EXPECT_LE(std::abs(samples.back().error), options.tolerance);
}

TEST(SimulatorTest, RejectsInvalidSimulationParameters) {
    DifferentialModel310 model(1.0, 0.0);
    PidController pid({1.0, 0.0, 0.0, 0.0, 100.0});
    SimulationOptions options;
    options.dt = 0.0;
    EXPECT_THROW(Simulator().run(model, pid, options), std::invalid_argument);
    options.dt = 0.1;
    options.tolerance = 0.0;
    options.stopOnTolerance = true;
    EXPECT_THROW(Simulator().run(model, pid, options), std::invalid_argument);
    options.tolerance = 0.01;
    options.maximumSteps = 0;
    EXPECT_THROW(Simulator().run(model, pid, options), std::invalid_argument);
}

TEST(CsvWriterTest, WritesExpectedHeader) {
    const std::string filename = "test_results_header.csv";
    const std::vector<Sample> samples = {{0, 20.0, 20.0, 0.0, 0.0}};
    ASSERT_TRUE(CsvWriter::save(filename, samples));
    std::ifstream file(filename);
    ASSERT_TRUE(file.good());
    std::string header;
    std::getline(file, header);
    EXPECT_EQ(header, "step,setpoint,error,control,output");
    file.close();
    std::remove(filename.c_str());
}

TEST(CsvWriterTest, WritesAllSampleValues) {
    const std::string filename = "test_results_values.csv";
    const std::vector<Sample> samples = {
        {0, 20.0, 20.0, 0.0, 0.0},
        {1, 20.0, 18.0, 5.0, 2.0}
    };
    ASSERT_TRUE(CsvWriter::save(filename, samples));
    std::ifstream file(filename);
    ASSERT_TRUE(file.good());
    const std::string content((std::istreambuf_iterator<char>(file)),
                              std::istreambuf_iterator<char>());
    EXPECT_NE(content.find("0,20,20,0,0"), std::string::npos);
    EXPECT_NE(content.find("1,20,18,5,2"), std::string::npos);
    file.close();
    std::remove(filename.c_str());
}

TEST(CsvWriterTest, ReturnsFalseForInvalidFilePath) {
    const std::vector<Sample> samples = {{0, 20.0, 20.0, 0.0, 0.0}};
    EXPECT_FALSE(CsvWriter::save("missing_test_directory/results.csv", samples));
}
