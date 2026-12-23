#include <gtest/gtest.h>
#include "StabilityAnalyzer.h"
#include <limits>
#include <sstream>
#include <string>
struct StabilityCase { double a; bool stable; };
class StabilityCases : public testing::TestWithParam<StabilityCase> {};
static std::string StabilityCaseName(const testing::TestParamInfo<StabilityCase>& info) {
    static const char* names[] = {
        "StablePositive", "StableNegative", "StableZero",
        "BoundaryPositive", "BoundaryNegative", "UnstablePositive",
        "UnstableNegative", "InfiniteCoefficient", "NotANumberCoefficient"
    };
    return names[info.index];
}
TEST_P(StabilityCases, Classification) {
    auto c=GetParam(); EXPECT_EQ(StabilityAnalyzer::isStable(c.a),c.stable);
    std::ostringstream out; EXPECT_EQ(StabilityAnalyzer::checkAndWarn(c.a,out),c.stable);
    EXPECT_EQ(out.str().empty(),c.stable);
}
INSTANTIATE_TEST_SUITE_P(Roots,StabilityCases,testing::Values(
    StabilityCase{.6,true},StabilityCase{-.9,true},StabilityCase{0,true},
    StabilityCase{1,false},StabilityCase{-1,false},StabilityCase{1.01,false},
    StabilityCase{-1.01,false},StabilityCase{std::numeric_limits<double>::infinity(),false},
    StabilityCase{std::numeric_limits<double>::quiet_NaN(),false}), StabilityCaseName);
TEST(Stability,Root) { EXPECT_DOUBLE_EQ(StabilityAnalyzer::root(-.6).real(),-.6); EXPECT_EQ(StabilityAnalyzer::root(-.6).imag(),0); }
