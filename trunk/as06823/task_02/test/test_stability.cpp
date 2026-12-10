#include "StabilityAnalyzer.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <string>

struct StabilityCase {
    std::string name;
    double a1;
    double a2;
    double a3;
    StabilityStatus expected;
};

class StabilityParameterizedTest
    : public ::testing::TestWithParam<StabilityCase> {};

TEST_P(
    StabilityParameterizedTest,
    ClassifiesCharacteristicRoots
) {
    const StabilityCase& testCase = GetParam();

    const StabilityResult result = StabilityAnalyzer::analyze(
        testCase.a1,
        testCase.a2,
        testCase.a3
    );

    EXPECT_EQ(result.status, testCase.expected)
        << testCase.name;

    EXPECT_EQ(
        result.isAsymptoticallyStable(),
        testCase.expected == StabilityStatus::Stable
    );

    EXPECT_EQ(
        result.requiresWarning(),
        testCase.expected != StabilityStatus::Stable
    );

    // Проверяем подстановку каждого найденного корня
    // в характеристическое уравнение:
    // z^3 - a1*z^2 - a2*z - a3 = 0.

    for (const auto& root : result.roots) {
        const auto residual =
            root * root * root
            - testCase.a1 * root * root
            - testCase.a2 * root
            - testCase.a3;

        EXPECT_NEAR(
            std::abs(residual),
            0.0,
            1e-8
        ) << testCase.name;
    }
}

INSTANTIATE_TEST_SUITE_P(
    StableBoundaryAndUnstableCases,
    StabilityParameterizedTest,
    ::testing::Values(
        // Три различных действительных корня:
        // 0.2, 0.3, 0.4.

        StabilityCase{
            "StableRoots",
            0.9, -0.26, 0.024,
            StabilityStatus::Stable
        },

        // Положительный корень на единичной окружности.

        StabilityCase{
            "PositiveUnitRoot",
            1.3, -0.32, 0.02,
            StabilityStatus::Marginal
        },

        // Отрицательный корень на единичной окружности.

        StabilityCase{
            "NegativeUnitRoot",
            -0.7, 0.28, -0.02,
            StabilityStatus::Marginal
        },

        // Один корень за пределами единичной окружности.

        StabilityCase{
            "UnstableRoot",
            1.4, -0.35, 0.022,
            StabilityStatus::Unstable
        },

        // Один действительный корень и пара комплексных:
        // 0.1, 0.5 + 0.5i, 0.5 - 0.5i.

        StabilityCase{
            "StableComplexPair",
            1.1, -0.6, 0.05,
            StabilityStatus::Stable
        },

        // Два одинаковых действительных корня:
        // 0.5, 0.5, 0.2.

        StabilityCase{
            "RepeatedRoots",
            1.2, -0.45, 0.05,
            StabilityStatus::Stable
        },

        // Три одинаковых действительных корня:
        // 0.5, 0.5, 0.5.

        StabilityCase{
            "TripleRoot",
            1.5, -0.75, 0.125,
            StabilityStatus::Stable
        }
    ),
    [](const ::testing::TestParamInfo<StabilityCase>& info) {
        return info.param.name;
    }
);

// ============================================================
// Characteristic roots
// ============================================================

TEST(StabilityAnalyzerTest, FindsRootOnUnitCircle) {
    const auto roots =
        StabilityAnalyzer::characteristicRoots(
            1.3, -0.32, 0.02
        );

    bool foundUnitRoot = false;

    for (const auto& root : roots) {
        if (std::abs(std::abs(root) - 1.0) < 1e-8) {
            foundUnitRoot = true;
        }
    }

    EXPECT_TRUE(foundUnitRoot);
}

TEST(StabilityAnalyzerTest, FindsRepeatedRoots) {
    const auto roots =
        StabilityAnalyzer::characteristicRoots(
            1.2, -0.45, 0.05
        );

    int repeatedRootCount = 0;

    for (const auto& root : roots) {
        if (std::abs(root - std::complex<double>(0.5, 0.0)) < 1e-8) {
            ++repeatedRootCount;
        }
    }

    EXPECT_EQ(repeatedRootCount, 2);
}

TEST(StabilityAnalyzerTest, FindsTripleRoot) {
    const auto roots =
        StabilityAnalyzer::characteristicRoots(
            1.5, -0.75, 0.125
        );

    for (const auto& root : roots) {
        EXPECT_NEAR(root.real(), 0.5, 1e-8);
        EXPECT_NEAR(root.imag(), 0.0, 1e-8);
    }
}

// ============================================================
// Stability boundary
// ============================================================

TEST(StabilityAnalyzerTest, ClassifiesRootJustInsideUnitCircle) {
    const StabilityResult result = StabilityAnalyzer::analyze(
        1.0 - 2e-9,
        0.0,
        0.0
    );

    EXPECT_EQ(result.status, StabilityStatus::Stable);
}

TEST(StabilityAnalyzerTest, ClassifiesRootInsideMarginalTolerance) {
    const StabilityResult result = StabilityAnalyzer::analyze(
        1.0 + 0.5e-9,
        0.0,
        0.0
    );

    EXPECT_EQ(result.status, StabilityStatus::Marginal);
}

TEST(StabilityAnalyzerTest, ClassifiesRootOutsideMarginalTolerance) {
    const StabilityResult result = StabilityAnalyzer::analyze(
        1.0 + 2e-9,
        0.0,
        0.0
    );

    EXPECT_EQ(result.status, StabilityStatus::Unstable);
}

TEST(StabilityAnalyzerTest, SupportsCustomTolerance) {
    const StabilityResult result = StabilityAnalyzer::analyze(
        1.0 + 5e-7,
        0.0,
        0.0,
        1e-6
    );

    EXPECT_EQ(result.status, StabilityStatus::Marginal);
}

// ============================================================
// Invalid coefficients
// ============================================================

TEST(StabilityAnalyzerTest, RejectsNonFiniteCoefficients) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        StabilityAnalyzer::analyze(inf, 0.0, 0.0),
        std::invalid_argument
    );

    EXPECT_THROW(
        StabilityAnalyzer::analyze(0.0, nan, 0.0),
        std::invalid_argument
    );

    EXPECT_THROW(
        StabilityAnalyzer::analyze(0.0, 0.0, -inf),
        std::invalid_argument
    );
}

TEST(StabilityAnalyzerTest, CharacteristicRootsRejectNonFiniteCoefficients) {
    const double nan = std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW(
        StabilityAnalyzer::characteristicRoots(nan, 0.0, 0.0),
        std::invalid_argument
    );

    EXPECT_THROW(
        StabilityAnalyzer::characteristicRoots(0.0, nan, 0.0),
        std::invalid_argument
    );

    EXPECT_THROW(
        StabilityAnalyzer::characteristicRoots(0.0, 0.0, nan),
        std::invalid_argument
    );
}

// ============================================================
// Tolerance validation
// ============================================================

TEST(StabilityAnalyzerTest, RejectsInvalidTolerance) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        StabilityAnalyzer::analyze(0.5, 0.0, 0.0, 0.0),
        std::invalid_argument
    );

    EXPECT_THROW(
        StabilityAnalyzer::analyze(0.5, 0.0, 0.0, -1.0),
        std::invalid_argument
    );

    EXPECT_THROW(
        StabilityAnalyzer::analyze(0.5, 0.0, 0.0, 0.1),
        std::invalid_argument
    );

    EXPECT_THROW(
        StabilityAnalyzer::analyze(0.5, 0.0, 0.0, 1.0),
        std::invalid_argument
    );

    EXPECT_THROW(
        StabilityAnalyzer::analyze(0.5, 0.0, 0.0, nan),
        std::invalid_argument
    );

    EXPECT_THROW(
        StabilityAnalyzer::analyze(0.5, 0.0, 0.0, inf),
        std::invalid_argument
    );
}

TEST(
    StabilityAnalyzerTest,
    ThrowsDedicatedExceptionForNonFiniteCalculatedRoots
) {
    EXPECT_THROW(
        StabilityAnalyzer::analyze(
            1e200,
            1e200,
            1e200
        ),
        StabilityAnalysisError
    );
}