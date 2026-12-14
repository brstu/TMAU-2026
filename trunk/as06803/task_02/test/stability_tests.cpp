#include "Model.h"
#include "StabilityAnalyzer.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

TEST(StabilityAnalyzerTest, DefaultCoefficientsAreStable) {
    const StabilityReport report = StabilityAnalyzer::analyzeModel18(0.5, 0.2);
    EXPECT_EQ(report.status, StabilityStatus::Stable);
    EXPECT_TRUE(report.isStable());
    EXPECT_LT(std::abs(report.firstRoot), 1.0);
    EXPECT_LT(std::abs(report.secondRoot), 1.0);
}

TEST(StabilityAnalyzerTest, ComplexRootsCanBeStable) {
    const StabilityReport report = StabilityAnalyzer::analyzeModel18(0.0, -0.25);
    EXPECT_EQ(report.status, StabilityStatus::Stable);
    EXPECT_NEAR(std::abs(report.firstRoot), 0.5, 1e-12);
    EXPECT_NEAR(std::abs(report.secondRoot), 0.5, 1e-12);
}

TEST(StabilityAnalyzerTest, RootOnUnitCircleIsBoundaryCase) {
    const StabilityReport report = StabilityAnalyzer::analyzeModel18(1.0, 0.0);
    EXPECT_EQ(report.status, StabilityStatus::Boundary);
    EXPECT_FALSE(report.isStable());
}

TEST(StabilityAnalyzerTest, RootOutsideUnitCircleIsUnstable) {
    const StabilityReport report = StabilityAnalyzer::analyzeModel18(1.5, 0.0);
    EXPECT_EQ(report.status, StabilityStatus::Unstable);
    EXPECT_FALSE(report.isStable());
}

TEST(StabilityAnalyzerTest, NegativeBoundaryRootIsDetected) {
    const StabilityReport report = StabilityAnalyzer::analyzeModel18(-1.0, 0.0);
    EXPECT_EQ(report.status, StabilityStatus::Boundary);
}

TEST(StabilityAnalyzerTest, ModelEmitsWarningForUnstableCoefficients) {
    const LinearModel18 model(1.5, 0.0, 0.3, 0.1);
    EXPECT_FALSE(model.isStable());
    EXPECT_NE(model.stabilityInfo().find("ПРЕДУПРЕЖДЕНИЕ"), std::string::npos);
}

TEST(StabilityAnalyzerTest, ModelReportsStableCoefficients) {
    const LinearModel18 model(0.5, 0.2, 0.3, 0.1);
    EXPECT_TRUE(model.isStable());
    EXPECT_NE(model.stabilityInfo().find("асимптотически устойчива"), std::string::npos);
}

TEST(StabilityAnalyzerTest, NonFiniteCoefficientsAreInvalid) {
    const StabilityReport report = StabilityAnalyzer::analyzeModel18(
        std::numeric_limits<double>::infinity(), 0.2
    );
    EXPECT_EQ(report.status, StabilityStatus::InvalidParameters);
    EXPECT_FALSE(report.isStable());
}
