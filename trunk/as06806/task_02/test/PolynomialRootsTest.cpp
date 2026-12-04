#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

#include "StabilityAnalyzer.h"

namespace {
bool containsRoot(
    const std::vector<std::complex<double>>& roots,
    std::complex<double> expected,
    double tol = 1e-9
) {
    return std::any_of(roots.begin(), roots.end(), [&](const auto& r) {
        return std::abs(r - expected) < tol;
    });
}
}

TEST(PolynomialRootsTest, EmptyPolynomialHasNoRoots) {
    EXPECT_TRUE(StabilityAnalyzer::polynomialRoots({}).empty());
}

TEST(PolynomialRootsTest, LinearPolynomial) {
    // z - 0.8 = 0
    const auto roots = StabilityAnalyzer::polynomialRoots({-0.8});
    ASSERT_EQ(roots.size(), 1u);
    EXPECT_NEAR(roots[0].real(), 0.8, 1e-12);
    EXPECT_NEAR(roots[0].imag(), 0.0, 1e-12);
}

TEST(PolynomialRootsTest, MultipleZeroRootsExact) {
    // z^3 = 0
    const auto roots = StabilityAnalyzer::polynomialRoots({0.0, 0.0, 0.0});
    ASSERT_EQ(roots.size(), 3u);
    for (const auto& r : roots) {
        EXPECT_NEAR(std::abs(r), 0.0, 1e-12);
    }
}

TEST(PolynomialRootsTest, CubicWithDistinctRealRoots) {
    // (z - 0.5)(z + 0.3)(z - 0.1) = z^3 - 0.3 z^2 - 0.13 z + 0.015
    const auto roots = StabilityAnalyzer::polynomialRoots({-0.3, -0.13, 0.015});
    ASSERT_EQ(roots.size(), 3u);
    EXPECT_TRUE(containsRoot(roots, {0.5, 0.0}));
    EXPECT_TRUE(containsRoot(roots, {-0.3, 0.0}));
    EXPECT_TRUE(containsRoot(roots, {0.1, 0.0}));
}

TEST(PolynomialRootsTest, CubicWithComplexConjugatePair) {
    // (z - 0.5)(z^2 + 0.64) = z^3 - 0.5 z^2 + 0.64 z - 0.32
    const auto roots = StabilityAnalyzer::polynomialRoots({-0.5, 0.64, -0.32});
    ASSERT_EQ(roots.size(), 3u);
    EXPECT_TRUE(containsRoot(roots, {0.5, 0.0}));
    EXPECT_TRUE(containsRoot(roots, {0.0, 0.8}));
    EXPECT_TRUE(containsRoot(roots, {0.0, -0.8}));
}
