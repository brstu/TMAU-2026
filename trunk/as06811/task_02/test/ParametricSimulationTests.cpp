#include <gtest/gtest.h>

#include <functional>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "DiffEquations.h"
#include "LinearModels.h"
#include "NonLinearModels.h"
#include "SimulationRunner.h"
#include "StabilityAnalyzer.h"

namespace {
using Factory = std::function<std::unique_ptr<ControlModel>()>;

struct SeqCase {
    std::string label;
    Factory makeModel;
    WaveformKind waveform;
    std::vector<double> expectedSteps;
};

class Variant10SequenceParamTest : public ::testing::TestWithParam<SeqCase> {};

TEST_P(Variant10SequenceParamTest, MatchesManualFirstFiveSteps) {
    const auto& c = GetParam();
    auto model = c.makeModel();
    WaveformSource input(c.waveform);

    const auto records = SimulationRunner::run(*model, input, static_cast<int>(c.expectedSteps.size()));
    ASSERT_EQ(records.size(), c.expectedSteps.size());
    for (std::size_t i = 0; i < records.size(); ++i) {
        EXPECT_EQ(records[i].stepNumber, static_cast<int>(i) + 1);
        EXPECT_NEAR(records[i].output, c.expectedSteps[i], 1e-5);
    }
}

INSTANTIATE_TEST_SUITE_P(
    Variant10AllModes,
    Variant10SequenceParamTest,
    ::testing::Values(
        SeqCase{"Model110_Step",     [] { return std::make_unique<Model1_10>(0.6, 1.0, 0.5); },          WaveformKind::Step,     {1.0, 1.6, 2.46, 2.976, 3.2856}},
        SeqCase{"Model110_Impulse",  [] { return std::make_unique<Model1_10>(0.6, 1.0, 0.5); },          WaveformKind::Impulse,  {1.0, 0.6, 0.86, 0.516, 0.3096}},
        SeqCase{"Model110_Harmonic", [] { return std::make_unique<Model1_10>(0.6, 1.0, 0.5); },          WaveformKind::Harmonic, {0.0, 0.841471, 1.414180, 1.410364, 0.544064}},
        SeqCase{"Model22_Step",      [] { return std::make_unique<Model2_2>(0.5, 2.0, -0.5, 0.8); },     WaveformKind::Step,     {1.6, 2.4, 2.8, 3.0, 3.1}},
        SeqCase{"Model22_Impulse",   [] { return std::make_unique<Model2_2>(0.5, 2.0, -0.5, 0.8); },     WaveformKind::Impulse,  {1.6, 0.8, 0.4, 0.2, 0.1}},
        SeqCase{"Model22_Harmonic",  [] { return std::make_unique<Model2_2>(0.5, 2.0, -0.5, 0.8); },     WaveformKind::Harmonic, {0.0, 1.6, 2.4, 1.482240, -0.258880}},
        SeqCase{"Model34_Step",      [] { return std::make_unique<Model3_4>(1.0, 0.1, 1.0); },           WaveformKind::Step,     {0.9, 0.819, 0.751924, 0.695385, 0.647029}},
        SeqCase{"Model34_Impulse",   [] { return std::make_unique<Model3_4>(1.0, 0.1, 1.0); },           WaveformKind::Impulse,  {0.9, 0.819, 0.751924, 0.695385, 0.647029}},
        SeqCase{"Model34_Harmonic",  [] { return std::make_unique<Model3_4>(1.0, 0.1, 1.0); },           WaveformKind::Harmonic, {0.9, 0.819, 0.751924, 0.695385, 0.647029}}
    ),
    [](const ::testing::TestParamInfo<SeqCase>& info) {
        return info.param.label;
    });

struct ConvergenceCase {
    std::string label;
    Factory makeModel;
    WaveformKind waveform;
    int steps;
    double steadyLimit;
    double tolerance;
};

class SteadyStateParamTest : public ::testing::TestWithParam<ConvergenceCase> {};

TEST_P(SteadyStateParamTest, ConvergesToAnalyticalLimit) {
    const auto& c = GetParam();
    auto model = c.makeModel();
    WaveformSource input(c.waveform);

    const auto records = SimulationRunner::run(*model, input, c.steps);
    EXPECT_NEAR(records.back().output, c.steadyLimit, c.tolerance);
}

INSTANTIATE_TEST_SUITE_P(
    Variant10Convergence,
    SteadyStateParamTest,
    ::testing::Values(
        ConvergenceCase{"Model110_Set1_Step",    [] { return std::make_unique<Model1_10>(0.6, 1.0, 0.5); },       WaveformKind::Step,    80, 3.75,        1e-5},
        ConvergenceCase{"Model110_Set2_Step",    [] { return std::make_unique<Model1_10>(0.25, 1.5, 0.75); },     WaveformKind::Step,    60, 3.0,         1e-5},
        ConvergenceCase{"Model110_Impulse",      [] { return std::make_unique<Model1_10>(0.6, 1.0, 0.5); },       WaveformKind::Impulse, 80, 0.0,         1e-5},
        ConvergenceCase{"Model22_SaturatedStep", [] { return std::make_unique<Model2_2>(0.5, 2.0, -0.5, 0.8); },  WaveformKind::Step,    60, 3.2,         1e-5},
        ConvergenceCase{"Model22_Impulse",       [] { return std::make_unique<Model2_2>(0.5, 2.0, -0.5, 0.8); },  WaveformKind::Impulse, 60, 0.0,         1e-5},
        ConvergenceCase{"Model34_Decay",         [] { return std::make_unique<Model3_4>(1.0, 0.1, 1.0); },        WaveformKind::Step,   200, 1.0 / 21.0,  1e-3}
    ),
    [](const ::testing::TestParamInfo<ConvergenceCase>& info) {
        return info.param.label;
    });
}  // namespace

TEST(SimulationRunnerTests, RejectsInvalidArgsAndFormatsCsv) {
    Model1_10 model(0.6, 1.0, 0.5);
    WaveformSource step(WaveformKind::Step);

    EXPECT_THROW(SimulationRunner::run(model, step, 0), std::invalid_argument);
    EXPECT_THROW(SimulationRunner::run(model, step, -4), std::invalid_argument);
    EXPECT_THROW(WaveformSource(WaveformKind::Step, 1.0).evaluate(-1), std::invalid_argument);
    EXPECT_THROW(WaveformSource(WaveformKind::Step, std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);

    std::ostringstream csv;
    SimulationRunner::writeCsv(csv, {{1, 1.0, 1.0}, {2, 1.0, 1.6}}, "Model 1.10", "Step");
    EXPECT_EQ(
        csv.str(),
        "step,u_tau,y_next,model,signal\n"
        "1,1,1,Model 1.10,Step\n"
        "2,1,1.6,Model 1.10,Step\n"
    );
}

TEST(SimulationRunnerTests, WaveformSourceTitlesAndEvaluation) {
    WaveformSource s(WaveformKind::Step, 2.0);
    WaveformSource p(WaveformKind::Impulse, 3.0);
    WaveformSource h(WaveformKind::Harmonic, 1.0);

    EXPECT_DOUBLE_EQ(s.evaluate(5), 2.0);
    EXPECT_DOUBLE_EQ(p.evaluate(0), 3.0);
    EXPECT_DOUBLE_EQ(p.evaluate(1), 0.0);
    EXPECT_NEAR(h.evaluate(1), std::sin(1.0), 1e-12);
    EXPECT_EQ(s.title(), "ступенчатое");
    EXPECT_EQ(p.title(), "импульсное");
    EXPECT_EQ(h.title(), "гармоническое");
    EXPECT_EQ(s.csvName(), "Step");
    EXPECT_EQ(p.csvName(), "Impulse");
    EXPECT_EQ(h.csvName(), "Harmonic");
    EXPECT_DOUBLE_EQ(p.amplitude(), 3.0);
    EXPECT_EQ(h.kind(), WaveformKind::Harmonic);
}

TEST(SimulationRunnerTests, DivergingModelThrowsRuntimeError) {
    Model1_10 unstable(2.0, 1.0, 0.0);
    WaveformSource step(WaveformKind::Step);
    EXPECT_FALSE(StabilityAnalyzer::isStable(unstable));
    EXPECT_THROW(SimulationRunner::run(unstable, step, 60), std::runtime_error);
}
