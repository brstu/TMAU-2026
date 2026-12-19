#include <gtest/gtest.h>
#include "StabilityAnalyzer.h"

#include <stdexcept>

// --- Model 1.4: первый порядок, z = a ---
TEST(StabilityAnalyzerTest, FirstOrderStable) {
    auto res = StabilityAnalyzer::analyzeFirstOrder(0.5);
    EXPECT_TRUE(res.isStable);
    ASSERT_EQ(res.roots.size(), 1u);
    EXPECT_NEAR(res.roots[0], 0.5, 1e-12);
}

TEST(StabilityAnalyzerTest, FirstOrderNegativeStable) {
    auto res = StabilityAnalyzer::analyzeFirstOrder(-0.9);
    EXPECT_TRUE(res.isStable);
    ASSERT_EQ(res.roots.size(), 1u);
    EXPECT_NEAR(res.roots[0], 0.9, 1e-12);
}

TEST(StabilityAnalyzerTest, FirstOrderUnstable) {
    auto res = StabilityAnalyzer::analyzeFirstOrder(1.5);
    EXPECT_FALSE(res.isStable);
    ASSERT_EQ(res.roots.size(), 1u);
    EXPECT_NEAR(res.roots[0], 1.5, 1e-12);
}

TEST(StabilityAnalyzerTest, FirstOrderBoundary) {
    auto res = StabilityAnalyzer::analyzeFirstOrder(1.0);
    EXPECT_FALSE(res.isStable); // |z|=1 — на границе, считаем неустойчивым
}

// --- Model 2.6: линеаризация z^2 + a2 = 0 ---
TEST(StabilityAnalyzerTest, SecondOrderStable) {
    // a2 = 0.5 => корни ±j*sqrt(0.5), |z| = sqrt(0.5) ≈ 0.707 < 1
    auto res = StabilityAnalyzer::analyzeSecondOrderNonlinear(0.1, 0.5, 0.5);
    EXPECT_TRUE(res.isStable);
    ASSERT_EQ(res.roots.size(), 2u);
    EXPECT_NEAR(res.roots[0], std::sqrt(0.5), 1e-12);
    EXPECT_NEAR(res.roots[1], std::sqrt(0.5), 1e-12);
}

TEST(StabilityAnalyzerTest, SecondOrderUnstable) {
    // a2 = 2.0 => корни ±j*sqrt(2), |z| = sqrt(2) ≈ 1.414 > 1
    auto res = StabilityAnalyzer::analyzeSecondOrderNonlinear(0.1, 2.0, 0.5);
    EXPECT_FALSE(res.isStable);
}

// --- Model 3.8 (Эйлер): z = 1 - a1*dt ---
TEST(StabilityAnalyzerTest, EulerLinearizedStable) {
    // a1=1.0, dt=0.1 => z = 1 - 0.1 = 0.9, |z| < 1
    auto res = StabilityAnalyzer::analyzeEulerLinearized(1.0, 0.1, 1.0, 0.1);
    EXPECT_TRUE(res.isStable);
    ASSERT_EQ(res.roots.size(), 1u);
    EXPECT_NEAR(res.roots[0], 0.9, 1e-12);
}

TEST(StabilityAnalyzerTest, EulerLinearizedUnstable) {
    // a1=-1.0, dt=0.1 => z = 1 + 0.1 = 1.1, |z| > 1
    auto res = StabilityAnalyzer::analyzeEulerLinearized(-1.0, 0.1, 1.0, 0.1);
    EXPECT_FALSE(res.isStable);
}

// --- Общий API ---
TEST(StabilityAnalyzerTest, EmptyCoefficientsThrows) {
    std::vector<double> empty;
    EXPECT_THROW(StabilityAnalyzer::analyzeLinear(empty), std::invalid_argument);
}