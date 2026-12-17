#include <gtest/gtest.h>

#include <cmath>
#include <string>

#include "LinearModel11.h"
#include "LinearModel19.h"
#include "NonlinearModel21.h"
#include "ODEModel33.h"
#include "StabilityAnalyzer.h"

TEST(StabilityAnalyzerTest, Model11StableMarginalAndUnstable) {
    EXPECT_TRUE(StabilityAnalyzer::analyze(LinearModel11(0.5, 1.0)).isStable());
    EXPECT_TRUE(StabilityAnalyzer::analyze(LinearModel11(-0.9, 1.0)).isStable());

    const auto marginal = StabilityAnalyzer::analyze(LinearModel11(1.0, 1.0));
    EXPECT_FALSE(marginal.isStable());
    EXPECT_TRUE(marginal.requiresWarning());
    EXPECT_EQ(marginal.status, StabilityStatus::Marginal);

    const auto unstable = StabilityAnalyzer::analyze(LinearModel11(-1.2, 1.0));
    EXPECT_FALSE(unstable.isStable());
    EXPECT_TRUE(unstable.requiresWarning());
    EXPECT_EQ(unstable.status, StabilityStatus::Unstable);
}

TEST(StabilityAnalyzerTest, Model19StableAndUnstable) {
    const auto stable = StabilityAnalyzer::analyze(LinearModel19(0.5, 0.2, 0.1, 1.0));
    EXPECT_TRUE(stable.isStable());
    EXPECT_FALSE(stable.requiresWarning());
    EXPECT_NEAR(stable.spectralRadius, 0.8649134, 1e-6);

    const auto unstable = StabilityAnalyzer::analyze(LinearModel19(1.2, 0.0, 0.0, 1.0));
    EXPECT_FALSE(unstable.isStable());
    EXPECT_TRUE(unstable.requiresWarning());
    EXPECT_NEAR(unstable.spectralRadius, 1.2, 1e-6);
}

TEST(StabilityAnalyzerTest, NonlinearModelReturnsNotApplicable) {
    NonlinearModel21 model(0.5, 0.1, 1.0, 0.5);
    const auto report = StabilityAnalyzer::analyze(model);
    EXPECT_EQ(report.status, StabilityStatus::NotApplicable);
    EXPECT_FALSE(report.requiresWarning());
    EXPECT_TRUE(StabilityAnalyzer::formatWarning(report, model.name()).empty());
}

struct ZPlaneBoundaryCase {
    std::string name;
    double a1, a2, a3;
    StabilityStatus expectedStatus;
    double expectedRadius;
};

class ZPlaneBoundaryTest : public ::testing::TestWithParam<ZPlaneBoundaryCase> {};

TEST_P(ZPlaneBoundaryTest, DetectsExactUnitCircleAndStability) {
    const auto& c = GetParam();
    const LinearModel19 model(c.a1, c.a2, c.a3, 1.0);
    const auto report = StabilityAnalyzer::analyze(model);

    EXPECT_EQ(report.status, c.expectedStatus);
    EXPECT_NEAR(report.spectralRadius, c.expectedRadius, 1e-5);
}

INSTANTIATE_TEST_SUITE_P(
    Model19ZPlane,
    ZPlaneBoundaryTest,
    ::testing::Values(
        ZPlaneBoundaryCase{"RootInside",             0.99,  0.0,  0.0, StabilityStatus::Stable,   0.99},
        ZPlaneBoundaryCase{"RootOutside",            1.01,  0.0,  0.0, StabilityStatus::Unstable, 1.01},
        ZPlaneBoundaryCase{"RootPlusOne",            1.0,   0.0,  0.0, StabilityStatus::Marginal, 1.0},
        ZPlaneBoundaryCase{"RootMinusOne",          -1.0,   0.0,  0.0, StabilityStatus::Marginal, 1.0},
        ZPlaneBoundaryCase{"ComplexPairOnCircle",    0.0,  -1.0,  0.0, StabilityStatus::Marginal, 1.0},
        ZPlaneBoundaryCase{"CubicRootsOfPlusOne",    0.0,   0.0,  1.0, StabilityStatus::Marginal, 1.0},
        ZPlaneBoundaryCase{"CubicRootsOfMinusOne",   0.0,   0.0, -1.0, StabilityStatus::Marginal, 1.0},
        ZPlaneBoundaryCase{"OneOnCircleOneInside",   0.5,   0.5,  0.0, StabilityStatus::Marginal, 1.0},
        ZPlaneBoundaryCase{"SlightlyUnstable",       0.5,   0.5,  0.1, StabilityStatus::Unstable, 1.0604327}
    ),
    [](const ::testing::TestParamInfo<ZPlaneBoundaryCase>& info) {
        return info.param.name;
    });

TEST(StabilityAnalyzerTest, JuryCriterionMatchesRootsOnGrid) {
    int checked = 0;
    for (double a1 = -1.5; a1 <= 1.5; a1 += 0.25) {
        for (double a2 = -1.5; a2 <= 1.5; a2 += 0.25) {
            for (double a3 = -1.5; a3 <= 1.5; a3 += 0.25) {
                const LinearModel19 model(a1, a2, a3, 1.0);
                const auto report = StabilityAnalyzer::analyze(model);
                if (std::fabs(report.spectralRadius - 1.0) < 1e-3) {
                    continue;
                }
                EXPECT_EQ(report.isStable(), report.spectralRadius < 1.0);
                ++checked;
            }
        }
    }
    EXPECT_GT(checked, 1000);
}

struct EulerStabilityCase {
    std::string name;
    double a;
    double dt;
    StabilityStatus expectedStatus;
    double expectedRadius;
};

class EulerStabilityTest : public ::testing::TestWithParam<EulerStabilityCase> {};

TEST_P(EulerStabilityTest, MatchesUnitCircleCriterion) {
    const auto& c = GetParam();
    const ODEModel33 model(c.a, 1.0, c.dt);
    const auto report = StabilityAnalyzer::analyze(model);

    EXPECT_EQ(report.status, c.expectedStatus);
    EXPECT_NEAR(report.spectralRadius, c.expectedRadius, 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    Model33Euler,
    EulerStabilityTest,
    ::testing::Values(
        EulerStabilityCase{"TypicalStable",     1.0, 0.2, StabilityStatus::Stable,   0.8},
        EulerStabilityCase{"Deadbeat",          1.0, 1.0, StabilityStatus::Stable,   0.0},
        EulerStabilityCase{"OscillatoryStable", 1.0, 1.5, StabilityStatus::Stable,   0.5},
        EulerStabilityCase{"BoundaryMinusOne",  1.0, 2.0, StabilityStatus::Marginal, 1.0},
        EulerStabilityCase{"BeyondBoundary",    1.0, 2.5, StabilityStatus::Unstable, 1.5},
        EulerStabilityCase{"NeutralZeroA",      0.0, 0.2, StabilityStatus::Marginal, 1.0},
        EulerStabilityCase{"NegativeAGrows",   -1.0, 0.2, StabilityStatus::Unstable, 1.2}
    ),
    [](const ::testing::TestParamInfo<EulerStabilityCase>& info) {
        return info.param.name;
    });

TEST(StabilityAnalyzerTest, WarningFormattingCoversStableMarginalAndUnstable) {
    EXPECT_TRUE(StabilityAnalyzer::formatWarning(
        StabilityAnalyzer::analyze(LinearModel19(0.5, 0.2, 0.1, 1.0)), "Модель 1.9"
    ).empty());

    const std::string marginalWarn = StabilityAnalyzer::formatWarning(
        StabilityAnalyzer::analyze(ODEModel33(1.0, 1.0, 2.0)), "Модель 3.3"
    );
    EXPECT_NE(marginalWarn.find("границе устойчивости"), std::string::npos);

    const std::string unstableWarn = StabilityAnalyzer::formatWarning(
        StabilityAnalyzer::analyze(LinearModel19(1.2, 0.0, 0.0, 1.0)), "Модель 1.9"
    );
    EXPECT_NE(unstableWarn.find("неустойчива"), std::string::npos);
    EXPECT_NE(unstableWarn.find("1.2"), std::string::npos);
}
