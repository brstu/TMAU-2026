#include "model.h"
#include "stability_analyzer.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

TEST(StabilityAnalyzerTest, Model12StableWhenAbsALessThanOne) {
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(0.0).status, StabilityStatus::Stable);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(0.5).status, StabilityStatus::Stable);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(-0.5).status, StabilityStatus::Stable);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(0.99).status, StabilityStatus::Stable);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(-0.99).status, StabilityStatus::Stable);
}

TEST(StabilityAnalyzerTest, Model12BoundaryWhenAbsAEqualOne) {
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(1.0).status, StabilityStatus::Boundary);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(-1.0).status, StabilityStatus::Boundary);
    EXPECT_FALSE(StabilityAnalyzer::analyzeModel12(1.0).isStable());
}

TEST(StabilityAnalyzerTest, Model12UnstableWhenAbsAGreaterThanOne) {
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(1.5).status, StabilityStatus::Unstable);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(-1.5).status, StabilityStatus::Unstable);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(2.0).status, StabilityStatus::Unstable);
}

TEST(StabilityAnalyzerTest, Model12NonFiniteIsInvalid) {
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(std::numeric_limits<double>::infinity()).status,
        StabilityStatus::InvalidParameters);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel12(std::numeric_limits<double>::quiet_NaN()).status,
        StabilityStatus::InvalidParameters);
}

TEST(StabilityAnalyzerTest, Model27SameCharacteristicAsModel12) {
    EXPECT_EQ(StabilityAnalyzer::analyzeModel27(0.5).status, StabilityStatus::Stable);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel27(1.0).status, StabilityStatus::Boundary);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel27(1.5).status, StabilityStatus::Unstable);
}

TEST(StabilityAnalyzerTest, Model35StableWithPositiveDt) {
    EXPECT_EQ(StabilityAnalyzer::analyzeModel35(1.0, 0.1).status, StabilityStatus::Stable);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel35(1.0, 0.0).status, StabilityStatus::InvalidParameters);
    EXPECT_EQ(StabilityAnalyzer::analyzeModel35(1.0, -0.1).status, StabilityStatus::InvalidParameters);
}

TEST(StabilityAnalyzerTest, MessageContainsRootAndVerdict) {
    const auto stableReport = StabilityAnalyzer::analyzeModel12(0.5);
    EXPECT_NE(stableReport.message().find("устойчива"), std::string::npos);

    const auto unstableReport = StabilityAnalyzer::analyzeModel12(1.5);
    EXPECT_NE(unstableReport.message().find("ПРЕДУПРЕЖДЕНИЕ"), std::string::npos);
}

TEST(StabilityAnalyzerTest, ModelEmitsWarningThroughIsStable) {
    const DelayModel model(1.5, 0.5, 2);
    EXPECT_FALSE(model.isStable());
    EXPECT_NE(model.stabilityInfo().find("ПРЕДУПРЕЖДЕНИЕ"), std::string::npos);
}

TEST(StabilityAnalyzerTest, ModelReportsStableCoefficients) {
    const DelayModel model(0.5, 0.5, 2);
    EXPECT_TRUE(model.isStable());
    EXPECT_NE(model.stabilityInfo().find("устойчива"), std::string::npos);
}

TEST(StabilityAnalyzerTest, RelayModelStabilityInfo) {
    const RelayModel stableModel(0.5, 1.0, 0.1);
    EXPECT_TRUE(stableModel.isStable());

    const RelayModel unstableModel(1.5, 1.0, 0.1);
    EXPECT_FALSE(unstableModel.isStable());
    EXPECT_NE(unstableModel.stabilityInfo().find("ПРЕДУПРЕЖДЕНИЕ"), std::string::npos);
}

TEST(StabilityAnalyzerTest, DifferentialModelStabilityInfo) {
    const DifferentialModel model(1.0, 0.1);
    EXPECT_TRUE(model.isStable());
}