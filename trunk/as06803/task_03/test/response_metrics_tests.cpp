#include "ResponseMetrics.h"

#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
    const std::vector<SimulationPoint> sampleResponse{
        {0, 1.0, 0.0, 1.0, 0.0},
        {1, 1.0, 1.5, -0.5, 0.0},
        {2, 1.0, 0.9, 0.1, 0.0},
        {3, 1.0, 1.0, 0.0, 0.0}
    };
}

TEST(ResponseMetricsTest, ComputesAbsoluteAndQuadraticErrors) {
    const auto metrics = evaluateResponse(sampleResponse, 0.5, 0.1);
    EXPECT_NEAR(metrics.meanAbsoluteError, 0.4, 1e-12);
    EXPECT_NEAR(metrics.rootMeanSquareError, std::sqrt(0.315), 1e-12);
    EXPECT_NEAR(metrics.maximumAbsoluteError, 1.0, 1e-12);
    EXPECT_NEAR(metrics.finalAbsoluteError, 0.0, 1e-12);
}

TEST(ResponseMetricsTest, IntegratesAbsoluteErrorByTrapezoids) {
    const auto metrics = evaluateResponse(sampleResponse, 0.5, 0.1);
    EXPECT_NEAR(metrics.integralAbsoluteError, 0.55, 1e-12);
}

TEST(ResponseMetricsTest, FindsFirstStepOfFinalToleranceInterval) {
    const auto metrics = evaluateResponse(sampleResponse, 0.5, 0.1);
    ASSERT_TRUE(metrics.settlingStep.has_value());
    EXPECT_EQ(metrics.settlingStep.value(), 2);
}

TEST(ResponseMetricsTest, DoesNotReportSettlingIfFinalErrorExceedsTolerance) {
    const std::vector<SimulationPoint> points{
        {0, 1.0, 1.0, 0.0, 0.0},
        {1, 1.0, 0.5, 0.5, 0.0}
    };
    EXPECT_FALSE(evaluateResponse(points, 0.1, 0.05).settlingStep.has_value());
}

TEST(ResponseMetricsTest, RejectsInvalidParameters) {
    EXPECT_THROW(evaluateResponse({}, 0.1, 0.05), std::invalid_argument);
    EXPECT_THROW(evaluateResponse(sampleResponse, 0.0, 0.05), std::invalid_argument);
    EXPECT_THROW(evaluateResponse(sampleResponse, 0.1, -1.0), std::invalid_argument);
}

TEST(ResponseMetricsTest, RejectsNonFiniteError) {
    const std::vector<SimulationPoint> points{
        {0, 1.0, 0.0, std::numeric_limits<double>::quiet_NaN(), 0.0}
    };
    EXPECT_THROW(evaluateResponse(points, 0.1, 0.05), std::invalid_argument);
}
