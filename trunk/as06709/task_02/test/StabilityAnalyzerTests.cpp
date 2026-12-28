#include <gtest/gtest.h>
#include <limits>

#include "StabilityAnalyzer.h"

TEST(StabilityAnalyzerTest, StableWhenAbsoluteCoefficientIsLessThanOne) {
    EXPECT_TRUE(StabilityAnalyzer::isStable(0.0));
    EXPECT_TRUE(StabilityAnalyzer::isStable(0.5));
    EXPECT_TRUE(StabilityAnalyzer::isStable(-0.99));
}

TEST(StabilityAnalyzerTest, BoundaryOnUnitCircleIsNotAsymptoticallyStable) {
    EXPECT_FALSE(StabilityAnalyzer::isStable(1.0));
    EXPECT_FALSE(StabilityAnalyzer::isStable(-1.0));
}

TEST(StabilityAnalyzerTest, UnstableWhenAbsoluteCoefficientExceedsOne) {
    EXPECT_FALSE(StabilityAnalyzer::isStable(1.01));
    EXPECT_FALSE(StabilityAnalyzer::isStable(-1.5));
}

TEST(StabilityAnalyzerTest, NonFiniteCoefficientsAreRejected) {
    EXPECT_FALSE(StabilityAnalyzer::isStable(std::numeric_limits<double>::infinity()));
    EXPECT_FALSE(StabilityAnalyzer::isStable(std::numeric_limits<double>::quiet_NaN()));
}
