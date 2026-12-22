#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

#include "Metrics.h"

namespace {

using tmau::control::evaluateMetrics;
using tmau::control::QualityMetrics;
using tmau::control::Sample;

Sample makeSample(long long index,
                  double output,
                  double setpoint,
                  double control = 0.0,
                  bool saturated = false,
                  double sampleTime = 1.0) {
    Sample sample;
    sample.index = index;
    sample.time = static_cast<double>(index) * sampleTime;
    sample.setpoint = setpoint;
    sample.output = output;
    sample.control = control;
    sample.error = setpoint - output;
    sample.saturated = saturated;
    return sample;
}

TEST(MetricsTest, EmptyJournalReturnsZeros) {
    const QualityMetrics metrics = evaluateMetrics({}, 1.0, 1.0);
    EXPECT_DOUBLE_EQ(metrics.overshootPercent, 0.0);
    EXPECT_DOUBLE_EQ(metrics.settlingTime, 0.0);
    EXPECT_FALSE(metrics.settled);
    EXPECT_DOUBLE_EQ(metrics.iae, 0.0);
    EXPECT_DOUBLE_EQ(metrics.ise, 0.0);
    EXPECT_EQ(metrics.saturatedSteps, 0u);
}

TEST(MetricsTest, ComputesIntegralCriteriaAndSteadyStateError) {
    std::vector<Sample> samples;
    samples.push_back(makeSample(1, 0.0, 1.0));
    samples.push_back(makeSample(2, 0.5, 1.0));
    for (int i = 3; i <= 20; ++i) {
        samples.push_back(makeSample(i, 1.0, 1.0, 2.0));
    }

    const QualityMetrics metrics = evaluateMetrics(samples, 1.0, 1.0);
    EXPECT_NEAR(metrics.iae, 1.5, 1e-12);
    EXPECT_NEAR(metrics.ise, 1.25, 1e-12);
    EXPECT_NEAR(metrics.steadyStateError, 0.0, 1e-12);
    EXPECT_NEAR(metrics.finalOutput, 1.0, 1e-12);
    EXPECT_NEAR(metrics.maxAbsControl, 2.0, 1e-12);
    EXPECT_TRUE(metrics.settled);
    EXPECT_NEAR(metrics.settlingTime, 3.0, 1e-12);
}

TEST(MetricsTest, DetectsOvershoot) {
    std::vector<Sample> samples;
    samples.push_back(makeSample(1, 0.5, 1.0));
    samples.push_back(makeSample(2, 1.2, 1.0));
    for (int i = 3; i <= 10; ++i) {
        samples.push_back(makeSample(i, 1.0, 1.0));
    }

    const QualityMetrics metrics = evaluateMetrics(samples, 1.0, 1.0);
    EXPECT_NEAR(metrics.overshootPercent, 20.0, 1e-9);
}

TEST(MetricsTest, ReportsNotSettledWhenErrorStaysOutsideBand) {
    std::vector<Sample> samples;
    for (int i = 1; i <= 10; ++i) {
        samples.push_back(makeSample(i, 0.5, 1.0));
    }

    const QualityMetrics metrics = evaluateMetrics(samples, 1.0, 1.0);
    EXPECT_FALSE(metrics.settled);
    EXPECT_NEAR(metrics.settlingTime, 10.0, 1e-12);
    EXPECT_NEAR(metrics.steadyStateError, -0.5, 1e-12);
}

TEST(MetricsTest, CountsSaturatedStepsAndSamplesTail) {
    std::vector<Sample> samples;
    for (int i = 1; i <= 20; ++i) {
        const bool saturated = i <= 4;
        samples.push_back(makeSample(i, 0.9, 1.0, 10.0, saturated));
    }

    const QualityMetrics metrics = evaluateMetrics(samples, 0.5, 1.0);
    EXPECT_EQ(metrics.saturatedSteps, 4u);
    EXPECT_NEAR(metrics.steadyStateError, -0.1, 1e-12);
    EXPECT_NEAR(metrics.iae, 20.0 * 0.1 * 0.5, 1e-12);
}

TEST(MetricsTest, ZeroSetpointDoesNotCreateOvershoot) {
    std::vector<Sample> samples;
    samples.push_back(makeSample(1, 0.0, 0.0));
    samples.push_back(makeSample(2, 0.5, 0.0));
    samples.push_back(makeSample(3, 0.0, 0.0));

    const QualityMetrics metrics = evaluateMetrics(samples, 1.0, 0.0);
    EXPECT_DOUBLE_EQ(metrics.overshootPercent, 0.0);
    EXPECT_TRUE(metrics.settled);
}

TEST(MetricsTest, RejectsInvalidArguments) {
    const std::vector<Sample> samples{makeSample(1, 1.0, 1.0)};
    EXPECT_THROW(evaluateMetrics(samples, 0.0, 1.0), std::invalid_argument);
    EXPECT_THROW(evaluateMetrics(samples, 1.0,
                                 std::numeric_limits<double>::quiet_NaN()),
                 std::invalid_argument);
    EXPECT_THROW(evaluateMetrics(samples, 1.0, 1.0, 0.0), std::invalid_argument);
}

}  // namespace
