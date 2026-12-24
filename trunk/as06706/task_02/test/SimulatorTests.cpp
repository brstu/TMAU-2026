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

struct Model12Case {
    double a;
    double b;
    int delay;
    double u0;
    double u1;
    double u2;
    double expectedY1;
    double expectedY2;
    double expectedY3;
};

class Model12ParameterizedTests : public ::testing::TestWithParam<Model12Case> {};

}  // namespace

TEST(SimulatorTests, RunsThreeStepsWithStepSignal) {
    const Model24Nonlinear model(0.5, 1.0);
    const StepSignal signal;

    const SimulationResult result = Simulator::run(model, signal, 3);

    ASSERT_EQ(result.output.size(), 4u);
    ASSERT_EQ(result.input.size(), 3u);
    EXPECT_TRUE(result.finite);
    EXPECT_DOUBLE_EQ(result.output[0], 0.0);
    const double y1 = std::log1p(1.0);
    const double y2 = 0.5 * y1 * std::cos(y1) + std::log1p(1.0);
    const double y3 = 0.5 * y2 * std::cos(y2) + std::log1p(1.0);
    EXPECT_NEAR(result.output[1], y1, 1e-12);
    EXPECT_NEAR(result.output[2], y2, 1e-12);
    EXPECT_NEAR(result.output[3], y3, 1e-12);
    EXPECT_DOUBLE_EQ(result.input[0], 1.0);
    EXPECT_DOUBLE_EQ(result.input[2], 1.0);
}

TEST(SimulatorTests, ZeroStepsReturnsInitialState) {
    const Model36Differential model(-0.1, 1.0);
    const StepSignal signal;

    const SimulationResult result = Simulator::run(model, signal, 0);

    ASSERT_EQ(result.output.size(), 1u);
    EXPECT_TRUE(result.input.empty());
    EXPECT_DOUBLE_EQ(result.output[0], 0.0);
    EXPECT_TRUE(result.finite);
}

TEST(SimulatorTests, NegativeStepCountThrows) {
    const Model12Linear model(0.5, 1.0, 2);
    const StepSignal signal;

    EXPECT_THROW(Simulator::run(model, signal, -1), std::invalid_argument);
}

TEST(SimulatorTests, NonPositiveTimeStepThrows) {
    const Model36Differential model(-0.1, 1.0);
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

TEST_P(Model12ParameterizedTests, MatchesManualCalculation) {
    const Model12Case parameters = GetParam();
    const Model12Linear model(parameters.a, parameters.b, parameters.delay);
    const SequenceSignal signal({parameters.u0, parameters.u1, parameters.u2});

    const SimulationResult result = Simulator::run(model, signal, 3);

    ASSERT_EQ(result.output.size(), 4u);
    EXPECT_NEAR(result.output[1], parameters.expectedY1, 1e-12);
    EXPECT_NEAR(result.output[2], parameters.expectedY2, 1e-12);
    EXPECT_NEAR(result.output[3], parameters.expectedY3, 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    Model12Cases,
    Model12ParameterizedTests,
    ::testing::Values(
        // k=1: y1 = 0, y2 = b*u0, y3 = a*y2 + b*u1
        Model12Case{0.5, 2.0, 1, 1.0, 3.0, 5.0, 0.0, 2.0, 7.0},
        // k=1 with negative a
        Model12Case{-0.5, 1.0, 1, 2.0, 4.0, 6.0, 0.0, 2.0, 3.0},
        // k=2: y1 = y2 = 0, y3 = b*u0
        Model12Case{0.8, 2.0, 2, 1.0, 3.0, 5.0, 0.0, 0.0, 2.0},
        // k=3: за три шага запаздывающий вход ещё не успевает повлиять
        Model12Case{0.5, 2.0, 3, 4.0, 1.0, 0.0, 0.0, 0.0, 0.0}
    )
);

TEST(SimulatorTests, HonorsTimeStepForDifferentialModel) {
    const Model36Differential model(-0.1, 2.0);
    const StepSignal signal;

    const SimulationResult result = Simulator::run(model, signal, 2, 0.1);

    // y1 = 0 + 0.1*(0 + 2*1) = 0.2
    // y2 = 0.2 + 0.1*(-0.1*0.008 + 2*1) = 0.39992
    ASSERT_EQ(result.output.size(), 3u);
    EXPECT_NEAR(result.output[1], 0.2, 1e-12);
    EXPECT_NEAR(result.output[2], 0.39992, 1e-12);
}
