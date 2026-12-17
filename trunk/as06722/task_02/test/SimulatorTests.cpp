#include "Models.h"
#include "Simulator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

class SequenceSignal final : public InputSignal {
private:
    std::vector<double> values_;

public:
    explicit SequenceSignal(std::vector<double> values) : values_(std::move(values)) {}

    std::string name() const override { return "Тестовая последовательность"; }
    double valueAt(int tau) const override { return values_.at(static_cast<std::size_t>(tau)); }
};

class BrokenModel final : public Model {
public:
    std::string name() const override { return "Broken"; }
    std::string formula() const override { return "NaN"; }
    double nextStep(int, const std::vector<double>&, const std::vector<double>&, double) const override {
        return std::numeric_limits<double>::quiet_NaN();
    }
};

struct Model14Case {
    double a;
    double b;
    double u0;
    double u1;
    double expectedY1;
    double expectedY2;
};

class Model14ParameterizedTests : public ::testing::TestWithParam<Model14Case> {};

}  // namespace

TEST(SimulatorTests, RunsThreeStepsWithStepSignal) {
    const Model14Linear model(0.8, 1.0);
    const StepSignal signal;

    const SimulationResult result = Simulator::run(model, signal, 3);

    ASSERT_EQ(result.output.size(), 4u);
    ASSERT_EQ(result.input.size(), 3u);
    EXPECT_TRUE(result.finite);
    EXPECT_DOUBLE_EQ(result.output[0], 0.0);
    EXPECT_DOUBLE_EQ(result.output[1], 1.0);
    EXPECT_DOUBLE_EQ(result.output[2], 0.8);
    EXPECT_DOUBLE_EQ(result.output[3], 0.64);
    EXPECT_DOUBLE_EQ(result.input[0], 1.0);
    EXPECT_DOUBLE_EQ(result.input[2], 1.0);
}

TEST(SimulatorTests, ZeroStepsReturnsInitialState) {
    const Model32Differential model(1.0);
    const StepSignal signal;

    const SimulationResult result = Simulator::run(model, signal, 0);

    ASSERT_EQ(result.output.size(), 1u);
    EXPECT_TRUE(result.input.empty());
    EXPECT_DOUBLE_EQ(result.output[0], 0.0);
    EXPECT_TRUE(result.finite);
}

TEST(SimulatorTests, NegativeStepCountThrows) {
    const Model14Linear model(0.8, 1.0);
    const StepSignal signal;

    EXPECT_THROW(Simulator::run(model, signal, -1), std::invalid_argument);
}

TEST(SimulatorTests, NonPositiveTimeStepThrows) {
    const Model32Differential model(1.0);
    const StepSignal signal;

    EXPECT_THROW(Simulator::run(model, signal, 3, 0.0), std::invalid_argument);
    EXPECT_THROW(Simulator::run(model, signal, 3, -0.5), std::invalid_argument);
}

TEST(SimulatorTests, StopsWhenModelReturnsNotANumber) {
    const BrokenModel model;
    const StepSignal signal;

    const SimulationResult result = Simulator::run(model, signal, 5);

    EXPECT_FALSE(result.finite);
    EXPECT_EQ(result.failedStep, 1);
    ASSERT_EQ(result.output.size(), 6u);
}

TEST_P(Model14ParameterizedTests, MatchesManualCalculation) {
    const Model14Case parameters = GetParam();
    const Model14Linear model(parameters.a, parameters.b);
    const SequenceSignal signal({parameters.u0, parameters.u1});

    const SimulationResult result = Simulator::run(model, signal, 2);

    ASSERT_EQ(result.output.size(), 3u);
    EXPECT_NEAR(result.output[1], parameters.expectedY1, 1e-12);
    EXPECT_NEAR(result.output[2], parameters.expectedY2, 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    Model14Cases,
    Model14ParameterizedTests,
    ::testing::Values(
        Model14Case{0.8, 1.0, 1.0, 1.0, 1.0, 0.8},
        Model14Case{0.5, 2.0, 1.0, 0.0, 2.0, -1.0},
        Model14Case{-0.5, 1.0, 2.0, 3.0, 2.0, 0.0},
        Model14Case{0.0, 0.5, 4.0, 1.0, 2.0, -1.5}
    )
);

TEST(SimulatorTests, HonorsTimeStepForDifferentialModel) {
    const Model32Differential model(2.0);
    const StepSignal signal;

    const SimulationResult result = Simulator::run(model, signal, 3, 0.25);

    EXPECT_DOUBLE_EQ(result.output[1], 0.5);
    EXPECT_DOUBLE_EQ(result.output[2], 1.0);
    EXPECT_DOUBLE_EQ(result.output[3], 1.5);
}
