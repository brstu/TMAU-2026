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
#include "PoleAnalysis.h"
#include "ZieglerNichols.h"

namespace {

    const PlantParams kParams;

    PlantFactory factoryFor(PlantKind kind) {
        return [kind] { return makePlant(kind, kParams); };
    }

    // Наибольший модуль корня замкнутого контура Model 1.7 с П-регулятором:
    // z^2 (z - a) + Kp (b1 z^2 + b2 z + b3) = 0  (метод Дюрана–Кернера)
    double maxRootLinear17(double kp) {
        const std::vector c{ 1.0, kParams.b1 * kp - kParams.a17, kParams.b2 * kp,
                             kParams.b3 * kp };
        auto eval = [&c](std::complex<double> z) {
            std::complex<double> r = 0.0;
            for (double v : c) {
                r = r * z + v;
            }
            return r;
        };
        std::vector<std::complex<double>> z = { { 1.0, 0.0 }, { 0.4, 0.9 }, { -0.65, 0.72 } };
        for (int it = 0; it < 500; ++it) {
            for (size_t i = 0; i < z.size(); ++i) {
                std::complex<double> d = 1.0;
                for (size_t j = 0; j < z.size(); ++j) {
                    if (j != i) {
                        d *= z[i] - z[j];
                    }
                }
                z[i] -= eval(z[i]) / d;
            }
        }
        double best = 0.0;
        for (const auto& r : z) {
            best = std::max(best, std::abs(r));
        }
        return best;
    }

    TEST(UltimateGainTest, FirstOrderPlantMatchesAnalyticalValue) {
        // Model 3.1 с нагревателем и П-регулятором: z = 1 - dt*(a + b*Kp); граница z = -1
        // Ku = (2/dt - a)/b = 19, колебания с периодом два такта: Tu = 0.2
        const UltimateParams u = findUltimateGain(factoryFor(PlantKind::Driven31), 20.0, 0.1);
        ASSERT_TRUE(u.found);
        EXPECT_NEAR(u.ku, 19.0, 19.0 * 1e-2);
        EXPECT_NEAR(u.tu, 0.2, 1e-9);
    }

    TEST(UltimateGainTest, FirstOrderPlantMatchesPoleAnalysisOfTask2) {
        // замкнутый контур 3.1 + П-регулятор — та же схема Эйлера с a' = a + b*Kp,
        // поэтому его полюс считает inspectModel3_1 из ПР №2
        const UltimateParams u = findUltimateGain(factoryFor(PlantKind::Driven31), 20.0, 0.1);
        ASSERT_TRUE(u.found);
        const double a = kParams.a31;
        const double b = kParams.b31;
        EXPECT_TRUE(stability::converges(stability::inspectModel3_1(a + b * 0.95 * u.ku, 0.1)));
        EXPECT_EQ(stability::inspectModel3_1(a + b * 1.05 * u.ku, 0.1).verdict,
                  stability::Verdict::Diverging);
        EXPECT_NEAR(stability::inspectModel3_1(a + b * u.ku, 0.1).spectralRadius, 1.0, 1e-3);
    }

    TEST(UltimateGainTest, InputDelayPlantMatchesClosedLoopRoots) {
        // объект устойчив (ПР №2: полюса 0, 0, a = 0.6)
        EXPECT_NEAR(stability::inspectModel1_7(kParams.a17).spectralRadius, 0.6, 1e-12);
        // корень z = -1: -1 - a + Kp(b1 - b2 + b3) = 0  ->  Ku = 1.6 / 0.4 = 4
        const UltimateParams u = findUltimateGain(factoryFor(PlantKind::Linear17), 20.0, 1.0);
        ASSERT_TRUE(u.found);
        EXPECT_NEAR(u.ku, 4.0, 4.0 * 1e-3);
        EXPECT_NEAR(maxRootLinear17(u.ku), 1.0, 2e-3);
        EXPECT_LT(maxRootLinear17(0.95 * u.ku), 1.0);
        EXPECT_GT(maxRootLinear17(1.05 * u.ku), 1.0);
        EXPECT_NEAR(u.tu, 2.0, 1e-9);
    }

    TEST(UltimateGainTest, UncontrollablePlantHasNoUltimateGain) {
        // у модели 3.1 без входа выход не зависит от Kp: колебаний нет ни при каком Kp
        const UltimateParams u = findUltimateGain(factoryFor(PlantKind::Decay31), 20.0, 0.1);
        EXPECT_FALSE(u.found);
        EXPECT_FALSE(isSustained(factoryFor(PlantKind::Decay31), 500.0, 20.0, 0.1));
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
        const UltimateParams u = findUltimateGain(factoryFor(PlantKind::Driven31), 20.0, 0.1, 5.0);
        EXPECT_FALSE(u.found);
        EXPECT_DOUBLE_EQ(u.ku, 0.0);
    }

    struct SustainCase {
        double kp;
        bool sustained;
    };

    class SustainedTest : public testing::TestWithParam<SustainCase> {};

    TEST_P(SustainedTest, FirstOrderPlant) {
        EXPECT_EQ(isSustained(factoryFor(PlantKind::Driven31), GetParam().kp, 10.0, 0.1),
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
