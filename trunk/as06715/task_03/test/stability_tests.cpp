#include "stability_analyzer.h"
#include <gtest/gtest.h>
#include <limits>

TEST(StabilityAnalyzerTest, Model12DetectsStability) {
    EXPECT_TRUE(StabilityAnalyzer::analyzeModel12(0.5).isStable());
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel12(1.5).isStable());
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel12(1.0).isStable());  // граница
}

TEST(StabilityAnalyzerTest, Model35InvalidDtAndNonFinite) {
    EXPECT_TRUE(StabilityAnalyzer::analyzeModel35(1.0, 0.1).isStable());
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel35(1.0, 0.0).isStable());
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel35(1.0, -0.1).isStable());
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel12(
        std::numeric_limits<double>::infinity()).isStable());
}