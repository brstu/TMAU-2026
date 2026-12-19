#include "PIDTuner.h"

#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>

TEST(PIDTunerTest, ChoosesCandidateWithLowerTrackingError) {
    const DifferentialModel32 model(0.5);
    SimulationConfig config;
    config.steps = 5;

    const auto result = tunePID(model, config,
        {{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}, {2.0, 0.0, 0.0}});
    EXPECT_DOUBLE_EQ(result.gains.kp, 2.0);
    EXPECT_LT(result.metrics.meanAbsoluteError, 1.0);
    EXPECT_EQ(result.evaluatedCandidates, 3u);
}

TEST(PIDTunerTest, SkipsInvalidGains) {
    const DifferentialModel32 model(0.5);
    const SimulationConfig config;
    const auto result = tunePID(model, config,
        {{-1.0, 0.0, 0.0}, {1.0, 0.1, 0.0},
         {std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0}});
    EXPECT_EQ(result.evaluatedCandidates, 1u);
    EXPECT_EQ(result.rejectedCandidates, 2u);
}

TEST(PIDTunerTest, KeepsFirstCandidateOnEqualScore) {
    const DifferentialModel32 model(0.0);
    const SimulationConfig config;
    const auto result = tunePID(model, config,
        {{1.0, 0.0, 0.0}, {2.0, 0.0, 0.0}});
    EXPECT_DOUBLE_EQ(result.gains.kp, 1.0);
}

TEST(PIDTunerTest, RejectsEmptySearch) {
    const DifferentialModel32 model(0.5);
    const SimulationConfig config;
    EXPECT_THROW(tunePID(model, config, {}), std::invalid_argument);
}

TEST(PIDTunerTest, RequiresComparableFixedStepHorizon) {
    const DifferentialModel32 model(0.5);
    SimulationConfig config;
    config.mode = SimulationMode::UntilTolerance;
    const std::vector<PIDGains> candidates{{1.0, 0.0, 0.0}};
    EXPECT_THROW(tunePID(model, config, candidates), std::invalid_argument);
}

TEST(PIDTunerTest, EnforcesActuatorLimitConfiguration) {
    const DifferentialModel32 model(0.5);
    const SimulationConfig config;
    TuningOptions options;
    options.minControl = 2.0;
    options.maxControl = 1.0;
    const std::vector<PIDGains> candidates{{1.0, 0.0, 0.0}};
    EXPECT_THROW(tunePID(model, config, candidates, options), std::invalid_argument);
}
