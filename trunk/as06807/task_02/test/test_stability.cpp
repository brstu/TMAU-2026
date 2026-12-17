#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <stdexcept>
#include <string>

#include "StabilityAnalyzer.h"

TEST(StabilityAnalyzerTest, StableRealRootInsideUnitCircle)
{
    const StabilityResult result = analyzeRoots({0.5});
    EXPECT_EQ(result.status, StabilityStatus::Stable);
    EXPECT_TRUE(result.isStable());
    EXPECT_FALSE(result.isUnstable());
    EXPECT_DOUBLE_EQ(result.maxMagnitude, 0.5);
}

TEST(StabilityAnalyzerTest, StableNegativeRoot)
{
    const StabilityResult result = analyzeRoots({-0.99});
    EXPECT_EQ(result.status, StabilityStatus::Stable);
    EXPECT_NEAR(result.maxMagnitude, 0.99, 1e-12);
}

TEST(StabilityAnalyzerTest, BoundaryPositiveRoot)
{
    const StabilityResult result = analyzeRoots({1.0});
    EXPECT_EQ(result.status, StabilityStatus::Marginal);
    EXPECT_FALSE(result.isStable());
    EXPECT_FALSE(result.isUnstable());
}

TEST(StabilityAnalyzerTest, BoundaryNegativeRoot)
{
    const StabilityResult result = analyzeRoots({-1.0});
    EXPECT_EQ(result.status, StabilityStatus::Marginal);
}

TEST(StabilityAnalyzerTest, UnstableRootOutsideUnitCircle)
{
    const StabilityResult result = analyzeRoots({1.0001});
    EXPECT_EQ(result.status, StabilityStatus::Unstable);
    EXPECT_TRUE(result.isUnstable());
}

TEST(StabilityAnalyzerTest, StableComplexRoot)
{
    const StabilityResult result = analyzeRoots({std::complex<double>(0.6, 0.6)});
    EXPECT_EQ(result.status, StabilityStatus::Stable);
    EXPECT_NEAR(result.maxMagnitude, std::sqrt(0.72), 1e-12);
}

TEST(StabilityAnalyzerTest, UnstableComplexRoot)
{
    const StabilityResult result = analyzeRoots({std::complex<double>(0.8, 0.8)});
    EXPECT_EQ(result.status, StabilityStatus::Unstable);
    EXPECT_NEAR(result.maxMagnitude, std::sqrt(1.28), 1e-12);
}

TEST(StabilityAnalyzerTest, WorstRootDeterminesStatus)
{
    const StabilityResult result = analyzeRoots(
        {0.2, std::complex<double>(-0.3, 0.1), 1.5});
    EXPECT_EQ(result.status, StabilityStatus::Unstable);
    EXPECT_DOUBLE_EQ(result.maxMagnitude, 1.5);
}

TEST(StabilityAnalyzerTest, EmptyRootsThrow)
{
    EXPECT_THROW(analyzeRoots({}), std::invalid_argument);
}

TEST(StabilityAnalyzerTest, NegativeToleranceThrows)
{
    EXPECT_THROW(analyzeRoots({0.5}, -1.0), std::invalid_argument);
}

TEST(StabilityAnalyzerTest, NoWarningForStableSystem)
{
    EXPECT_TRUE(stabilityWarning(analyzeRoots({0.5})).empty());
}

TEST(StabilityAnalyzerTest, WarningForMarginalSystem)
{
    const std::string warning = stabilityWarning(analyzeRoots({1.0}));
    EXPECT_FALSE(warning.empty());
    EXPECT_NE(warning.find("boundary"), std::string::npos);
}

TEST(StabilityAnalyzerTest, WarningForUnstableSystem)
{
    const std::string warning = stabilityWarning(analyzeRoots({1.2}));
    EXPECT_FALSE(warning.empty());
    EXPECT_NE(warning.find("unstable"), std::string::npos);
}
