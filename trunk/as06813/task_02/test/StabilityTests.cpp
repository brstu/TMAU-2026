#include <gtest/gtest.h>
#include <limits>
#include "StabilityAnalyzer.h"

TEST(StabilityAnalyzerTests, DefaultLinearModelIsStable) {
    const auto result = StabilityAnalyzer::analyzeSecondOrder(0.8, -0.2);
    EXPECT_TRUE(result.stable);
    EXPECT_GT(result.condition1, 0.0);
    EXPECT_GT(result.condition2, 0.0);
    EXPECT_GT(result.condition3, 0.0);
}

TEST(StabilityAnalyzerTests, DetectsUnstablePositiveBoundary) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeSecondOrder(1.0, 0.0).stable);
}

TEST(StabilityAnalyzerTests, DetectsUnstableNegativeBoundary) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeSecondOrder(-1.0, 0.0).stable);
}

TEST(StabilityAnalyzerTests, DetectsViolationOfThirdJuryCondition) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeSecondOrder(0.0, -1.0).stable);
}

TEST(StabilityAnalyzerTests, RejectsNanCoefficients) {
    const auto result = StabilityAnalyzer::analyzeSecondOrder(
        std::numeric_limits<double>::quiet_NaN(), 0.0);
    EXPECT_FALSE(result.stable);
    EXPECT_FALSE(result.message.empty());
}

TEST(StabilityAnalyzerTests, RejectsInfiniteCoefficients) {
    EXPECT_FALSE(StabilityAnalyzer::analyzeSecondOrder(
        0.0, std::numeric_limits<double>::infinity()).stable);
}


TEST(StabilityAnalyzerTests, ReturnsUnstableMessageForBoundaryCase) {
    const auto result = StabilityAnalyzer::analyzeSecondOrder(1.0, 0.0);
    EXPECT_FALSE(result.stable);
    EXPECT_NE(result.message.find("неустойчива"), std::string::npos);
    EXPECT_DOUBLE_EQ(result.condition1, 0.0);
}

TEST(StabilityAnalyzerTests, RejectsNanInSecondCoefficient) {
    const auto result = StabilityAnalyzer::analyzeSecondOrder(
        0.0, std::numeric_limits<double>::quiet_NaN());
    EXPECT_FALSE(result.stable);
    EXPECT_NE(result.message.find("конечными"), std::string::npos);
}
