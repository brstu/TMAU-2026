#include "StabilityAnalyzer.h"
#include "Model.h"

#include <gtest/gtest.h>
#include <cmath>
#include <limits>

/** @brief Checks classification of roots inside the unit circle. */
TEST(StabilityAnalyzerTest, ClassifiesStableRealRoots) {
    const auto report = StabilityAnalyzer::analyzeModel18(0.5, 0.2);
    EXPECT_EQ(report.status, StabilityStatus::Stable);
    EXPECT_TRUE(report.isStable());
    EXPECT_LT(std::abs(report.firstRoot), 1.0);
    EXPECT_LT(std::abs(report.secondRoot), 1.0);
}

/** @brief A complex conjugate pair with magnitude 0.5 is stable. */
TEST(StabilityAnalyzerTest, ClassifiesComplexStableRoots) {
    const auto report = StabilityAnalyzer::analyzeModel18(0.0, -0.25);
    EXPECT_EQ(report.status, StabilityStatus::Stable);
    EXPECT_NEAR(std::abs(report.firstRoot), 0.5, 1e-12);
    EXPECT_NEAR(std::abs(report.secondRoot), 0.5, 1e-12);
}

TEST(StabilityAnalyzerTest, DetectsUnitCircleBoundary) {
    const auto report = StabilityAnalyzer::analyzeModel18(1.0, 0.0);
    EXPECT_EQ(report.status, StabilityStatus::Boundary);
    EXPECT_FALSE(report.isStable());
}

TEST(StabilityAnalyzerTest, DetectsUnstableRoot) {
    const auto report = StabilityAnalyzer::analyzeModel18(1.2, 0.0);
    EXPECT_EQ(report.status, StabilityStatus::Unstable);
    EXPECT_FALSE(report.isStable());
}

TEST(StabilityAnalyzerTest, RejectsNonFiniteCoefficient) {
    const auto report = StabilityAnalyzer::analyzeModel18(
        std::numeric_limits<double>::infinity(), 0.0);
    EXPECT_EQ(report.status, StabilityStatus::InvalidParameters);
}

TEST(ModelStepTest, DifferentialModelUsesEulerStep) {
    const DifferentialModel32 model(0.5);
    EXPECT_NEAR(model.nextStep(1.0, 0.0, 2.0, 0.0, 0.1),
                1.1, 1e-12);
}

TEST(ModelStepTest, LinearModelDelegatesStabilityCheck) {
    const LinearModel18 stable(0.5, 0.2, 0.3, 0.1);
    const LinearModel18 unstable(1.2, 0.0, 0.3, 0.1);
    EXPECT_TRUE(stable.isStable());
    EXPECT_FALSE(unstable.isStable());
}
