#include <gtest/gtest.h>
#include <cmath>
#include <sstream>
#include <string>
#include "model1-8.h"
#include "stability_core.h"

namespace
{
    template <class T>
    std::string labelOf(const testing::TestParamInfo<T>& info)
    {
        return "case" + std::to_string(info.index);
    }

    struct StabilityCase
    {
        // FIX: каждое объявление — отдельная строка
        double a1;
        double a2;
        bool expectedStable;
    };
    class RootTest : public testing::TestWithParam<StabilityCase> {};
    TEST_P(RootTest, IsStableMatchesRootPosition)
    {
        EXPECT_EQ(isStable(GetParam().a1, GetParam().a2),
                  GetParam().expectedStable);
    }
    INSTANTIATE_TEST_SUITE_P(Roots, RootTest, testing::Values(
        StabilityCase{0.5, 0.2,  true},
        StabilityCase{0.0, 0.0,  true},
        StabilityCase{0.0, -0.5, true},
        StabilityCase{1.0, 0.0,  false},
        StabilityCase{-1.0, 0.0, false},
        StabilityCase{2.0, 0.0,  false},
        StabilityCase{0.0, 1.0,  false},
        StabilityCase{0.0, 2.0,  false}
    ), labelOf<StabilityCase>);

    TEST(VerdictTest, CheckStabilityGivesThreeVerdicts)
    {
        EXPECT_TRUE(checkStability(0.5, 0.2) == Stability::Stable);
        EXPECT_TRUE(checkStability(1.0, 0.0) == Stability::Boundary);
        EXPECT_TRUE(checkStability(2.0, 0.0) == Stability::Unstable);
    }

    TEST(WarningTest, NoWarningWhenStable)
    {
        std::ostringstream out;
        EXPECT_FALSE(warnIfUnstable(0.5, 0.2, out));
        EXPECT_TRUE(out.str().empty());
    }
    TEST(WarningTest, WarningWhenUnstable)
    {
        std::ostringstream out;
        EXPECT_TRUE(warnIfUnstable(2.0, 0.0, out));
        EXPECT_NE(out.str().find("ПРЕДУПРЕЖДЕНИЕ"), std::string::npos);
    }
    TEST(WarningTest, WarningOnBoundary)
    {
        std::ostringstream out;
        EXPECT_TRUE(warnIfUnstable(1.0, 0.0, out));
        EXPECT_NE(out.str().find("границе"), std::string::npos);
    }

    TEST(BehaviourTest, StableModelDecays)
    {
        ArModel m(0.5, 0.2, 0.0, 0.0);
        m.setInitial(1.0);
        // FIX: каждое объявление — отдельная строка
        double y = 1.0;
        double up1 = 0.0;
        double up2 = 0.0;
        for (int i = 0; i < 200; ++i)
            y = m.calculateStep(0.0, up1, up2);
        EXPECT_LT(std::abs(y), 1e-6);
    }
    TEST(BehaviourTest, UnstableModelGrows)
    {
        ArModel m(2.0, 0.0, 0.0, 0.0);
        m.setInitial(1.0);
        // FIX: каждое объявление — отдельная строка
        double y = 1.0;
        double up1 = 0.0;
        double up2 = 0.0;
        for (int i = 0; i < 20; ++i)
            y = m.calculateStep(0.0, up1, up2);
        EXPECT_GT(std::abs(y), 1000.0);
    }
}
