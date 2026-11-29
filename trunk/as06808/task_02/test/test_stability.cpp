#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

#include "CubicDiffModel.h"
#include "LinearModel18.h"
#include "SaturationModel.h"
#include "StabilityAnalyzer.h"

TEST(StabilityAnalyzer, FindsRealRootsOfQuadratic) {
    // z^2 - 0.5z - 0.24 = 0 -> корни 0.8 и -0.3
    const std::vector<double> coefficients{1.0, -0.5, -0.24};
    const std::vector<std::complex<double>> roots = StabilityAnalyzer::findRoots(coefficients);

    ASSERT_EQ(roots.size(), 2U);
    std::vector<double> realParts;
    for (const std::complex<double>& root : roots) {
        realParts.push_back(root.real());
    }
    std::sort(realParts.begin(), realParts.end());

    EXPECT_NEAR(realParts[0], -0.3, 1e-8);
    EXPECT_NEAR(realParts[1], 0.8, 1e-8);
}

TEST(StabilityAnalyzer, DegreeOneHasSingleRoot) {
    // 2z - 4 = 0 -> z = 2
    const std::vector<std::complex<double>> roots = StabilityAnalyzer::findRoots({2.0, -4.0});
    ASSERT_EQ(roots.size(), 1U);
    EXPECT_NEAR(roots[0].real(), 2.0, 1e-12);
    EXPECT_NEAR(roots[0].imag(), 0.0, 1e-12);
}

TEST(StabilityAnalyzer, StableSystemHasMagnitudesBelowOne) {
    const StabilityReport report = StabilityAnalyzer::analyze({1.0, -0.5, -0.24});
    ASSERT_TRUE(report.analyzed);
    EXPECT_TRUE(report.stable);
    EXPECT_FALSE(report.marginal);
    EXPECT_NEAR(report.maxMagnitude, 0.8, 1e-8);
}

TEST(StabilityAnalyzer, DetectsUnstableSystem) {
    // z^2 - 2z + 0.5 = 0 -> корни 1.707 и 0.293
    const StabilityReport report = StabilityAnalyzer::analyze({1.0, -2.0, 0.5});
    ASSERT_TRUE(report.analyzed);
    EXPECT_FALSE(report.stable);
    EXPECT_FALSE(report.marginal);
    EXPECT_GT(report.maxMagnitude, 1.0);
    EXPECT_NE(report.message.find("НЕУСТОЙЧИВА"), std::string::npos);
}

TEST(StabilityAnalyzer, DetectsBoundaryOfStability) {
    // z^2 - 2z + 1 = (z - 1)^2 -> двойной корень z = 1
    const StabilityReport report = StabilityAnalyzer::analyze({1.0, -2.0, 1.0});
    ASSERT_TRUE(report.analyzed);
    EXPECT_FALSE(report.stable);
    EXPECT_TRUE(report.marginal);
    EXPECT_NEAR(report.maxMagnitude, 1.0, 1e-6);
}

TEST(StabilityAnalyzer, EmptyPolynomialIsNotAnalyzable) {
    const StabilityReport report = StabilityAnalyzer::analyze(std::vector<double>{});
    EXPECT_FALSE(report.analyzed);
    EXPECT_FALSE(report.message.empty());
}

TEST(StabilityAnalyzer, AnalyzesLinearModelPolynomial) {
    // y(t+1) = 0.6y(t) - 0.25y(t-1) -> z^2 - 0.6z + 0.25 = 0, |z| = 0.5
    const LinearModel18 model(0.6, -0.25, 0.4, 0.15);
    const StabilityReport report = StabilityAnalyzer::analyze(model);

    ASSERT_TRUE(report.analyzed);
    EXPECT_TRUE(report.stable);
    EXPECT_NEAR(report.maxMagnitude, 0.5, 1e-8);
    EXPECT_FALSE(report.equation.empty());
}

TEST(StabilityAnalyzer, UnstableLinearModelProducesWarning) {
    const LinearModel18 model(1.8, 0.5, 1.0, 0.0);
    const StabilityReport report = StabilityAnalyzer::analyze(model);

    ASSERT_TRUE(report.analyzed);
    EXPECT_FALSE(report.stable);

    const std::string warning = StabilityAnalyzer::buildWarning(model, report);
    EXPECT_NE(warning.find("ВНИМАНИЕ"), std::string::npos);
    EXPECT_NE(warning.find("1.8"), std::string::npos);
}

TEST(StabilityAnalyzer, NonlinearModelIsSkipped) {
    const SaturationModel model(0.7, 1.0, -1.5, 1.5);
    const StabilityReport report = StabilityAnalyzer::analyze(model);

    EXPECT_FALSE(report.analyzed);
    EXPECT_NE(report.message.find("неприменим"), std::string::npos);
}

TEST(StabilityAnalyzer, DifferentialModelIsSkipped) {
    const CubicDiffModel model(-0.05, 0.8, 0.1);
    const StabilityReport report = StabilityAnalyzer::analyze(model);
    EXPECT_FALSE(report.analyzed);
}

TEST(StabilityAnalyzer, HighOrderPolynomialIsSolved) {
    // (z - 0.5)^3 = z^3 - 1.5z^2 + 0.75z - 0.125
    const StabilityReport report =
        StabilityAnalyzer::analyze({1.0, -1.5, 0.75, -0.125});

    ASSERT_TRUE(report.analyzed);
    EXPECT_TRUE(report.stable);
    EXPECT_NEAR(report.maxMagnitude, 0.5, 1e-4);
}
