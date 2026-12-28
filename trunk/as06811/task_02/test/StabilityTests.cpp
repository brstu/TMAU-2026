#include <gtest/gtest.h>

#include <string>

#include "DiffEquations.h"
#include "LinearModels.h"
#include "NonLinearModels.h"
#include "StabilityAnalyzer.h"

TEST(StabilityTests, LinearModel110StableAndUnstableVerdict) {
    EXPECT_TRUE(StabilityAnalyzer::isStable(Model1_10(0.6, 1.0, 0.5)));
    EXPECT_TRUE(StabilityAnalyzer::isStable(Model1_10(-0.75, 1.0, 0.5)));
    EXPECT_FALSE(StabilityAnalyzer::isStable(Model1_10(1.2, 1.0, 0.5)));
    EXPECT_FALSE(StabilityAnalyzer::isStable(Model1_10(-1.2, 1.0, 0.5)));
}

TEST(StabilityTests, LinearModel11StableAndUnstableVerdict) {
    EXPECT_TRUE(StabilityAnalyzer::isStable(Model1_1(0.9, 1.0)));
    EXPECT_TRUE(StabilityAnalyzer::isStable(Model1_1(-0.9, 1.0)));
    EXPECT_FALSE(StabilityAnalyzer::isStable(Model1_1(1.05, 1.0)));
    EXPECT_FALSE(StabilityAnalyzer::isStable(Model1_1(-1.05, 1.0)));
}

TEST(StabilityTests, NonlinearAndOdeModelsAreNotApplicable) {
    Model2_2 sat(0.5, 2.0, -0.5, 0.8);
    Model3_4 ode(1.0, 0.1, 1.0);

    const auto r22 = StabilityAnalyzer::evaluate(sat);
    EXPECT_EQ(r22.state, StabilityState::NotApplicable);
    EXPECT_FALSE(r22.shouldWarn());
    EXPECT_TRUE(StabilityAnalyzer::buildWarning(r22, sat.title()).empty());

    const auto r34 = StabilityAnalyzer::evaluate(ode);
    EXPECT_EQ(r34.state, StabilityState::NotApplicable);
    EXPECT_FALSE(r34.shouldWarn());
}

TEST(StabilityTests, WarningTextContainsPoleAndReasonForBoundaryAndUnstable) {
    const auto boundary = StabilityAnalyzer::evaluate(Model1_10(1.0, 1.0, 0.5));
    EXPECT_EQ(boundary.state, StabilityState::OnBoundary);
    EXPECT_TRUE(boundary.shouldWarn());
    const std::string bWarn = StabilityAnalyzer::buildWarning(boundary, "Модель 1.10");
    EXPECT_NE(bWarn.find("границе устойчивости"), std::string::npos);

    const auto unstable = StabilityAnalyzer::evaluate(Model1_10(-1.3, 1.0, 0.5));
    EXPECT_EQ(unstable.state, StabilityState::Unstable);
    EXPECT_TRUE(unstable.shouldWarn());
    const std::string uWarn = StabilityAnalyzer::buildWarning(unstable, "Модель 1.10");
    EXPECT_NE(uWarn.find("неустойчива"), std::string::npos);
    EXPECT_NE(uWarn.find("1.300000"), std::string::npos);

    const auto stable = StabilityAnalyzer::evaluate(Model1_10(0.5, 1.0, 0.5));
    EXPECT_TRUE(StabilityAnalyzer::buildWarning(stable, "Модель 1.10").empty());
}

namespace {
struct ZPlaneCase {
    std::string label;
    double poleA1;
    StabilityState expectedState;
    bool expectedStable;
    bool expectedWarn;
};

class ZPlaneUnitCircleParamTest : public ::testing::TestWithParam<ZPlaneCase> {};

TEST_P(ZPlaneUnitCircleParamTest, VerifiesUnitCircleBoundaryAndStability) {
    const auto& c = GetParam();
    const Model1_10 model(c.poleA1, 1.0, 0.5);
    const auto res = StabilityAnalyzer::evaluate(model);

    EXPECT_EQ(res.state, c.expectedState);
    EXPECT_EQ(res.isStable(), c.expectedStable);
    EXPECT_EQ(res.shouldWarn(), c.expectedWarn);
    EXPECT_NEAR(res.maxPoleRadius, std::abs(c.poleA1), 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    Model110ZPlaneSweep,
    ZPlaneUnitCircleParamTest,
    ::testing::Values(
        ZPlaneCase{"ZeroPole",          0.0,   StabilityState::Stable,     true,  false},
        ZPlaneCase{"PositiveStable",    0.6,   StabilityState::Stable,     true,  false},
        ZPlaneCase{"NegativeStable",   -0.6,   StabilityState::Stable,     true,  false},
        ZPlaneCase{"NearPosBoundary",   0.999, StabilityState::Stable,     true,  false},
        ZPlaneCase{"NearNegBoundary",  -0.999, StabilityState::Stable,     true,  false},
        ZPlaneCase{"ExactPlusOne",      1.0,   StabilityState::OnBoundary, false, true},
        ZPlaneCase{"ExactMinusOne",    -1.0,   StabilityState::OnBoundary, false, true},
        ZPlaneCase{"JustOutsidePos",    1.001, StabilityState::Unstable,   false, true},
        ZPlaneCase{"JustOutsideNeg",   -1.001, StabilityState::Unstable,   false, true},
        ZPlaneCase{"StronglyUnstable",  1.8,   StabilityState::Unstable,   false, true}
    ),
    [](const ::testing::TestParamInfo<ZPlaneCase>& info) {
        return info.param.label;
    });
}  // namespace
