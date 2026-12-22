/**
 * @file test_ziegler_nichols.cpp
 * @brief Тесты метода Зиглера–Никольса. Критический коэффициент сверяется
 *        с аналитическим расчётом и с анализатором устойчивости из ПР №2.
 */
#include <gtest/gtest.h>

#include <algorithm>
#include <complex>
#include <string>
#include <vector>

#include "Plant.h"
#include "StabilityAnalyzer.h"
#include "ZieglerNichols.h"

namespace {

    const PlantParams kParams;

    PlantFactory factoryFor(PlantKind kind) {
        return [kind] { return makePlant(kind, kParams); };
    }

    // Наибольший модуль корня замкнутого контура Model 1.5 с П-регулятором:
    // z^(k+1) - (a1 - b*Kp) z^k - a2 = 0
    double maxRootLinear15(double kp) {
        std::vector<double> coeffs(static_cast<size_t>(kParams.k) + 2, 0.0);
        coeffs[0] = 1.0;
        coeffs[1] = -(kParams.a1 - kParams.b15 * kp);
        coeffs.back() -= kParams.a2;
        double best = 0.0;
        for (const auto& z : polynomialRoots(coeffs)) {
            best = std::max(best, std::abs(z));
        }
        return best;
    }

    TEST(UltimateGainTest, FirstOrderPlantMatchesAnalyticalValue) {
        // Model 3.3 с П-регулятором: z = 1 - dt*(a + b*Kp); граница z = -1
        // Ku = (2/dt - a)/b = 19, колебания с периодом два такта: Tu = 0.2
        const UltimateParams u = findUltimateGain(factoryFor(PlantKind::Diff33), 20.0, 0.1);
        ASSERT_TRUE(u.found);
        EXPECT_NEAR(u.ku, 19.0, 19.0 * 1e-2);
        EXPECT_NEAR(u.tu, 0.2, 1e-9);
    }

    TEST(UltimateGainTest, DelayedPlantMatchesStabilityAnalyzerOfTask2) {
        const UltimateParams u = findUltimateGain(factoryFor(PlantKind::Linear15), 20.0, 1.0);
        ASSERT_TRUE(u.found);
        // на границе наибольший корень лежит на единичной окружности
        EXPECT_NEAR(maxRootLinear15(u.ku), 1.0, 2e-3);
        EXPECT_LT(maxRootLinear15(0.95 * u.ku), 1.0);
        EXPECT_GT(maxRootLinear15(1.05 * u.ku), 1.0);
        EXPECT_NEAR(u.tu, 2.0, 1e-9);
    }

    TEST(UltimateGainTest, NonlinearPlantHasFiniteUltimateGain) {
        const UltimateParams u = findUltimateGain(factoryFor(PlantKind::Nonlinear29), 20.0, 1.0);
        ASSERT_TRUE(u.found);
        EXPECT_GT(u.ku, 1.0);
        EXPECT_GT(u.tu, 0.0);
        EXPECT_FALSE(isSustained(factoryFor(PlantKind::Nonlinear29), 0.8 * u.ku, 20.0, 1.0));
        EXPECT_TRUE(isSustained(factoryFor(PlantKind::Nonlinear29), 1.2 * u.ku, 20.0, 1.0));
    }

    TEST(UltimateGainTest, NotFoundBelowLimit) {
        const UltimateParams u = findUltimateGain(factoryFor(PlantKind::Diff33), 20.0, 0.1, 5.0);
        EXPECT_FALSE(u.found);
        EXPECT_DOUBLE_EQ(u.ku, 0.0);
    }

    struct SustainCase {
        double kp;
        bool sustained;
    };

    class SustainedTest : public testing::TestWithParam<SustainCase> {};

    TEST_P(SustainedTest, FirstOrderPlant) {
        EXPECT_EQ(isSustained(factoryFor(PlantKind::Diff33), GetParam().kp, 10.0, 0.1),
                  GetParam().sustained);
    }

    INSTANTIATE_TEST_SUITE_P(Gains, SustainedTest, testing::Values(
        SustainCase{ 1.0, false }, SustainCase{ 9.5, false }, SustainCase{ 18.5, false },
        SustainCase{ 19.5, true }, SustainCase{ 40.0, true }
    ), [](const auto& info) { return "case" + std::to_string(info.index); });

    TEST(ZieglerNicholsTableTest, ClassicRules) {
        UltimateParams u;
        u.found = true;
        u.ku = 10.0;
        u.tu = 2.0;
        const PidGains p = zieglerNicholsGains(u, ZnType::P);
        EXPECT_DOUBLE_EQ(p.kp, 5.0);
        EXPECT_DOUBLE_EQ(p.ki, 0.0);
        EXPECT_DOUBLE_EQ(p.kd, 0.0);
        const PidGains pi = zieglerNicholsGains(u, ZnType::PI);
        EXPECT_DOUBLE_EQ(pi.kp, 4.5);
        EXPECT_DOUBLE_EQ(pi.ki, 2.7);
        EXPECT_DOUBLE_EQ(pi.kd, 0.0);
        const PidGains pid = zieglerNicholsGains(u, ZnType::PID);
        EXPECT_DOUBLE_EQ(pid.kp, 6.0);
        EXPECT_DOUBLE_EQ(pid.ki, 6.0);
        EXPECT_DOUBLE_EQ(pid.kd, 1.5);
    }

    TEST(ZieglerNicholsTableTest, ZeroPeriodDisablesIntegral) {
        UltimateParams u;
        u.ku = 4.0;
        u.tu = 0.0;
        EXPECT_DOUBLE_EQ(zieglerNicholsGains(u, ZnType::PI).ki, 0.0);
        EXPECT_DOUBLE_EQ(zieglerNicholsGains(u, ZnType::PID).ki, 0.0);
    }

} // namespace
