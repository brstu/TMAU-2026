#include <gtest/gtest.h>

#include <cmath>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "LinearModel11.h"
#include "LinearModel19.h"
#include "NonlinearModel21.h"
#include "ODEModel33.h"
#include "SignalGenerator.h"
#include "Simulator.h"
#include "StabilityAnalyzer.h"

namespace {
using ModelFactory = std::function<std::unique_ptr<Model>()>;

double fixedPointModel21(double a, double b, double c, double d) {
    const double rhs = c + d * std::sin(1.0);
    return (-(1.0 - a) + std::sqrt((1.0 - a) * (1.0 - a) + 4.0 * b * rhs)) / (2.0 * b);
}

struct SequenceCase {
    std::string name;
    ModelFactory make;
    SignalType signal;
    std::vector<double> expected;
};

class SimulationSequenceTest : public ::testing::TestWithParam<SequenceCase> {};

TEST_P(SimulationSequenceTest, FirstFiveStepsMatchManualCalculation) {
    const auto& c = GetParam();
    auto model = c.make();
    SignalGenerator source(c.signal);

    const auto points = Simulator::run(*model, source, static_cast<int>(c.expected.size()));
    ASSERT_EQ(points.size(), c.expected.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        EXPECT_EQ(points[i].step, static_cast<int>(i) + 1);
        EXPECT_NEAR(points[i].y, c.expected[i], 1e-6);
    }
}

INSTANTIATE_TEST_SUITE_P(
    Variant9NineCombinations,
    SimulationSequenceTest,
    ::testing::Values(
        SequenceCase{"Model19_Step",     [] { return std::make_unique<LinearModel19>(0.5, 0.2, 0.1, 1.0); }, SignalType::Step,     {1.0, 1.5, 1.95, 2.375, 2.7275}},
        SequenceCase{"Model19_Impulse",  [] { return std::make_unique<LinearModel19>(0.5, 0.2, 0.1, 1.0); }, SignalType::Impulse,  {1.0, 0.5, 0.45, 0.425, 0.3525}},
        SequenceCase{"Model19_Harmonic", [] { return std::make_unique<LinearModel19>(0.5, 0.2, 0.1, 1.0); }, SignalType::Harmonic, {0.0, 0.841471, 1.330033, 0.974431, 0.080567}},
        SequenceCase{"Model21_Step",     [] { return std::make_unique<NonlinearModel21>(0.5, 0.1, 1.0, 0.5); }, SignalType::Step,     {1.0, 1.920735, 2.281103, 2.192365, 1.996575}},
        SequenceCase{"Model21_Impulse",  [] { return std::make_unique<NonlinearModel21>(0.5, 0.1, 1.0, 0.5); }, SignalType::Impulse,  {1.0, 0.920735, 0.360368, 0.095408, 0.034718}},
        SequenceCase{"Model21_Harmonic", [] { return std::make_unique<NonlinearModel21>(0.5, 0.1, 1.0, 0.5); }, SignalType::Harmonic, {0.0, 0.841471, 1.702845, 1.316271, -0.318309}},
        SequenceCase{"Model33_Step",     [] { return std::make_unique<ODEModel33>(1.0, 1.0, 0.2); }, SignalType::Step,     {0.2, 0.36, 0.488, 0.5904, 0.67232}},
        SequenceCase{"Model33_Impulse",  [] { return std::make_unique<ODEModel33>(1.0, 1.0, 0.2); }, SignalType::Impulse,  {0.2, 0.16, 0.128, 0.1024, 0.08192}},
        SequenceCase{"Model33_Harmonic", [] { return std::make_unique<ODEModel33>(1.0, 1.0, 0.2); }, SignalType::Harmonic, {0.0, 0.168294, 0.316495, 0.281420, 0.073775}}
    ),
    [](const ::testing::TestParamInfo<SequenceCase>& info) {
        return info.param.name;
    });

struct ConvergenceCase {
    std::string name;
    ModelFactory make;
    SignalType signal;
    int steps;
    double expectedFinal;
    double tolerance;
};

class SimulationConvergenceTest : public ::testing::TestWithParam<ConvergenceCase> {};

TEST_P(SimulationConvergenceTest, ConvergesToExpectedSteadyState) {
    const auto& c = GetParam();
    auto model = c.make();
    SignalGenerator source(c.signal);

    const auto points = Simulator::run(*model, source, c.steps);
    EXPECT_NEAR(points.back().y, c.expectedFinal, c.tolerance);
}

std::vector<ConvergenceCase> makeConvergenceCases() {
    return {
        {"Model11_Step",       [] { return std::make_unique<LinearModel11>(0.6, 2.0); }, SignalType::Step, 120, 2.0 / 0.4, 1e-6},
        {"Model19_Set1_Step",  [] { return std::make_unique<LinearModel19>(0.5, 0.2, 0.1, 1.0); }, SignalType::Step, 400, 1.0 / 0.2, 1e-6},
        {"Model19_Set2_Step",  [] { return std::make_unique<LinearModel19>(0.2, 0.1, 0.05, 2.0); }, SignalType::Step, 200, 2.0 / 0.65, 1e-6},
        {"Model19_Osc_Step",   [] { return std::make_unique<LinearModel19>(-0.5, 0.2, 0.0, 1.0); }, SignalType::Step, 300, 1.0 / 1.3, 1e-6},
        {"Model33_Set1_Step",  [] { return std::make_unique<ODEModel33>(1.0, 1.0, 0.2); }, SignalType::Step, 200, 1.0, 1e-6},
        {"Model33_Set2_Step",  [] { return std::make_unique<ODEModel33>(2.0, 3.0, 0.1); }, SignalType::Step, 200, 1.5, 1e-6},
        {"Model21_Step",       [] { return std::make_unique<NonlinearModel21>(0.5, 0.1, 1.0, 0.5); }, SignalType::Step, 300, fixedPointModel21(0.5, 0.1, 1.0, 0.5), 1e-6},
        {"Model19_Impulse",    [] { return std::make_unique<LinearModel19>(0.5, 0.2, 0.1, 1.0); }, SignalType::Impulse, 400, 0.0, 1e-6},
        {"Model21_Impulse",    [] { return std::make_unique<NonlinearModel21>(0.5, 0.1, 1.0, 0.5); }, SignalType::Impulse, 300, 0.0, 1e-6},
        {"Model33_Impulse",    [] { return std::make_unique<ODEModel33>(1.0, 1.0, 0.2); }, SignalType::Impulse, 200, 0.0, 1e-6},
    };
}

INSTANTIATE_TEST_SUITE_P(
    SteadyStateConvergence,
    SimulationConvergenceTest,
    ::testing::ValuesIn(makeConvergenceCases()),
    [](const ::testing::TestParamInfo<ConvergenceCase>& info) {
        return info.param.name;
    });

struct DivergenceCase {
    std::string name;
    double a1, a2, a3;
    bool expectDivergence;
};

class StabilityVsSimulationTest : public ::testing::TestWithParam<DivergenceCase> {};

TEST_P(StabilityVsSimulationTest, SimulationMatchesStabilityVerdict) {
    const auto& c = GetParam();
    LinearModel19 model(c.a1, c.a2, c.a3, 1.0);
    SignalGenerator source(SignalType::Step);

    EXPECT_EQ(!StabilityAnalyzer::analyze(model).isStable(), c.expectDivergence);
    if (c.expectDivergence) {
        EXPECT_THROW(Simulator::run(model, source, 2000), std::runtime_error);
    } else {
        EXPECT_NO_THROW(Simulator::run(model, source, 2000));
    }
}

INSTANTIATE_TEST_SUITE_P(
    Model19StabilityConsistency,
    StabilityVsSimulationTest,
    ::testing::Values(
        DivergenceCase{"StableSet",        0.5, 0.2, 0.1, false},
        DivergenceCase{"StableOsc",       -0.5, 0.2, 0.0, false},
        DivergenceCase{"UnstableA1Pos",    1.5, 0.0, 0.0, true},
        DivergenceCase{"UnstableA1Neg",   -1.5, 0.0, 0.0, true},
        DivergenceCase{"UnstableA3Large",  0.0, 0.0, 1.5, true}
    ),
    [](const ::testing::TestParamInfo<DivergenceCase>& info) {
        return info.param.name;
    });
}

TEST(SimulatorTest, RejectsNonPositiveStepsAndFormatsCsv) {
    LinearModel19 model(0.5, 0.2, 0.1, 1.0);
    SignalGenerator source(SignalType::Step);
    EXPECT_THROW(Simulator::run(model, source, 0), std::invalid_argument);
    EXPECT_THROW(Simulator::run(model, source, -3), std::invalid_argument);

    std::ostringstream out;
    Simulator::writeCsv(out, {{1, 1.0, 0.5}, {2, 0.0, 0.25}}, "Model 1.9", "Step");
    EXPECT_EQ(
        out.str(),
        "step,u_tau,y_next,model,signal\n"
        "1,1,0.5,Model 1.9,Step\n"
        "2,0,0.25,Model 1.9,Step\n"
    );
}
