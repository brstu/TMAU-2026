#include "StabilityAnalyzer.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

TEST(StabilityAnalyzerTests, PositiveStablePole) {
    const StabilityResult result = StabilityAnalyzer::analyzeModel12(0.8);

    EXPECT_TRUE(result.asymptoticallyStable);
    EXPECT_FALSE(result.marginallyStable);
    EXPECT_DOUBLE_EQ(result.maxAbsPole, 0.8);
    EXPECT_NE(result.summary.find("устойчива"), std::string::npos);
}

TEST(StabilityAnalyzerTests, NegativeStablePole) {
    const StabilityResult result = StabilityAnalyzer::analyzeModel12(-0.8);

    EXPECT_TRUE(result.asymptoticallyStable);
    EXPECT_FALSE(result.marginallyStable);
    EXPECT_DOUBLE_EQ(result.maxAbsPole, 0.8);
}

TEST(StabilityAnalyzerTests, ZeroPoleIsStable) {
    const StabilityResult result = StabilityAnalyzer::analyzeModel12(0.0);

    EXPECT_TRUE(result.asymptoticallyStable);
    EXPECT_DOUBLE_EQ(result.maxAbsPole, 0.0);
}

TEST(StabilityAnalyzerTests, PoleInsideUnitCircleNearBoundary) {
    const StabilityResult result = StabilityAnalyzer::analyzeModel12(0.999);

    EXPECT_TRUE(result.asymptoticallyStable);
    EXPECT_FALSE(result.marginallyStable);
}

TEST(StabilityAnalyzerTests, PositiveUnitPoleIsBoundary) {
    const StabilityResult result = StabilityAnalyzer::analyzeModel12(1.0);

    EXPECT_FALSE(result.asymptoticallyStable);
    EXPECT_TRUE(result.marginallyStable);
}

TEST(StabilityAnalyzerTests, NegativeUnitPoleIsBoundary) {
    const StabilityResult result = StabilityAnalyzer::analyzeModel12(-1.0);

    EXPECT_FALSE(result.asymptoticallyStable);
    EXPECT_TRUE(result.marginallyStable);
}

TEST(StabilityAnalyzerTests, PoleOutsideUnitCircleIsUnstable) {
    const StabilityResult result = StabilityAnalyzer::analyzeModel12(1.2);

    EXPECT_FALSE(result.asymptoticallyStable);
    EXPECT_FALSE(result.marginallyStable);
    EXPECT_DOUBLE_EQ(result.maxAbsPole, 1.2);
}

TEST(StabilityAnalyzerTests, MultiplePolesUseWorstPole) {
    const StabilityResult result = StabilityAnalyzer::analyzePoles({0.2, -0.9, 0.5});

    EXPECT_TRUE(result.asymptoticallyStable);
    EXPECT_DOUBLE_EQ(result.maxAbsPole, 0.9);
}

TEST(StabilityAnalyzerTests, EmptyPoleListThrows) {
    EXPECT_THROW(StabilityAnalyzer::analyzePoles({}), std::invalid_argument);
}

TEST(StabilityAnalyzerTests, NaNPoleThrows) {
    EXPECT_THROW(StabilityAnalyzer::analyzeModel12(std::numeric_limits<double>::quiet_NaN()),
                 std::invalid_argument);
}

TEST(StabilityAnalyzerTests, StableWarningDoesNotContainAlarm) {
    const std::string message = StabilityAnalyzer::warningMessage(
        StabilityAnalyzer::analyzeModel12(0.8));

    EXPECT_NE(message.find("выполнен"), std::string::npos);
    EXPECT_EQ(message.find("ПРЕДУПРЕЖДЕНИЕ"), std::string::npos);
}

TEST(StabilityAnalyzerTests, UnstableWarningContainsAlarm) {
    const std::string message = StabilityAnalyzer::warningMessage(
        StabilityAnalyzer::analyzeModel12(1.5));

    EXPECT_NE(message.find("ПРЕДУПРЕЖДЕНИЕ"), std::string::npos);
    EXPECT_NE(message.find("|a| >= 1"), std::string::npos);
}

