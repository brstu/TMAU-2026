// Тесты модуля анализа устойчивости (StabilityAnalyzer, reportStability, Model::isStable).
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "simulator.hpp"
#include "test_utils.hpp"

using ::testing::_;
using ::testing::DoAll;
using ::testing::HasSubstr;
using ::testing::Not;
using ::testing::Return;
using ::testing::SetArgReferee;

namespace {

// ------------------------------------------------ модель 1.1: корень z = a

struct FirstOrderCase {
    double a;
    bool stable;
};

class FirstOrderStability : public ::testing::TestWithParam<FirstOrderCase> {};

// Модель 1.1: z - a = 0, z = a, устойчива при |a| < 1; граница |a| = 1 неустойчива.
TEST_P(FirstOrderStability, MatchesAnalyticCriterion) {
    const auto [a, stable] = GetParam();
    EXPECT_EQ(StabilityAnalyzer::isStable({a}), stable) << "a = " << a;
}

INSTANTIATE_TEST_SUITE_P(Z_plane, FirstOrderStability, ::testing::Values(
    FirstOrderCase{0.0, true},
    FirstOrderCase{0.5, true},
    FirstOrderCase{-0.5, true},
    FirstOrderCase{0.999, true},
    FirstOrderCase{-0.999, true},
    FirstOrderCase{1.0, false},
    FirstOrderCase{-1.0, false},
    FirstOrderCase{1.001, false},
    FirstOrderCase{-1.001, false},
    FirstOrderCase{2.0, false}));

TEST(StabilityAnalyzer, FirstOrderRootEqualsA) {
    const StabilityReport report = StabilityAnalyzer::analyze({0.8});
    ASSERT_EQ(report.roots.size(), 1u);
    EXPECT_NEAR(report.roots[0].real(), 0.8, 1e-12);
    EXPECT_NEAR(report.roots[0].imag(), 0.0, 1e-12);
    EXPECT_NEAR(report.spectralRadius, 0.8, 1e-12);
    EXPECT_TRUE(report.stable);
}

// ------------------------------------------------ старшие порядки

struct HighOrderCase {
    std::vector<double> yc;
    double radius;  // эталонный спектральный радиус (numpy.roots)
    bool stable;
};

class HighOrderStability : public ::testing::TestWithParam<HighOrderCase> {};

TEST_P(HighOrderStability, SpectralRadiusAndVerdict) {
    const auto& [yc, radius, stable] = GetParam();
    const StabilityReport report = StabilityAnalyzer::analyze(yc);
    EXPECT_EQ(report.roots.size(), yc.size());
    EXPECT_NEAR(report.spectralRadius, radius, 1e-6);
    EXPECT_EQ(report.stable, stable);
}

INSTANTIATE_TEST_SUITE_P(Z_plane, HighOrderStability, ::testing::Values(
    HighOrderCase{{0.5, 0.2}, 0.762348, true},              // вещественные корни
    HighOrderCase{{0.0, -0.25}, 0.5, true},                 // комплексные корни ±0.5i
    HighOrderCase{{0.0, -0.99}, 0.994987, true},            // комплексные, у границы
    HighOrderCase{{0.0, -1.0}, 1.0, false},                 // комплексные на границе |z| = 1
    HighOrderCase{{0.5, 0.6}, 1.063941, false},
    HighOrderCase{{1.0, 0.5}, 1.366025, false},
    HighOrderCase{{0.5, 0.2, 0.1}, 0.864913, true},         // 3-й порядок
    HighOrderCase{{0.5, 0.2, 0.4}, 1.051758, false}));

TEST(StabilityAnalyzer, ModelWithoutFeedbackHasNoRoots) {
    const StabilityReport report = StabilityAnalyzer::analyze({});
    EXPECT_TRUE(report.roots.empty());
    EXPECT_DOUBLE_EQ(report.spectralRadius, 0.0);
    EXPECT_TRUE(report.stable);
    EXPECT_THAT(report.description(), HasSubstr("не содержит корней"));
}

TEST(StabilityAnalyzer, DescriptionListsAllRoots) {
    const std::string text = StabilityAnalyzer::analyze({0.5, 0.2}).description();
    EXPECT_THAT(text, HasSubstr("z1 = "));
    EXPECT_THAT(text, HasSubstr("z2 = "));
    EXPECT_THAT(text, HasSubstr("|z|="));
}

// ------------------------------------------------ Model::isStable

TEST(ModelStability, Model11StableForDefaultCoefficients) {
    const Model11 model{Params{}};
    std::string info;
    EXPECT_TRUE(model.isStable(info));
    EXPECT_THAT(info, HasSubstr("z1 = 0.8000"));
}

class Model11Stability : public ::testing::TestWithParam<FirstOrderCase> {};

TEST_P(Model11Stability, UsesCoefficientFromParams) {
    const auto [a, stable] = GetParam();
    Params p;
    p.v["a"] = a;
    const Model11 model{p};
    std::string info;
    EXPECT_EQ(model.isStable(info), stable) << "a = " << a;
    EXPECT_FALSE(info.empty());
}

INSTANTIATE_TEST_SUITE_P(Z_plane, Model11Stability, ::testing::Values(
    FirstOrderCase{0.9, true},
    FirstOrderCase{-0.9, true},
    FirstOrderCase{1.0, false},
    FirstOrderCase{1.5, false},
    FirstOrderCase{-1.5, false}));

// Для моделей блоков 2 и 3 проверка не применима: возвращается true и поясняющий текст.
TEST(ModelStability, NonlinearAndOdeModelsAreNotAnalyzed) {
    const Model23 nonlinear{Params{}};
    const Model35 ode{Params{}};
    std::string info;
    EXPECT_TRUE(nonlinear.isStable(info));
    EXPECT_THAT(info, HasSubstr("не применима"));
    info.clear();
    EXPECT_TRUE(ode.isStable(info));
    EXPECT_THAT(info, HasSubstr("не применима"));
}

// ------------------------------------------------ предупреждение в консоли

TEST(ReportStability, StableModelPrintsNoWarning) {
    std::ostringstream out;
    const Model11 model{Params{}};
    EXPECT_TRUE(reportStability(model, out));
    EXPECT_THAT(out.str(), HasSubstr("Устойчивость:"));
    EXPECT_THAT(out.str(), Not(HasSubstr("ПРЕДУПРЕЖДЕНИЕ")));
}

TEST(ReportStability, UnstableModelPrintsWarning) {
    Params p;
    p.v["a"] = 1.5;
    const Model11 model{p};
    std::ostringstream out;
    EXPECT_FALSE(reportStability(model, out));
    EXPECT_THAT(out.str(), HasSubstr("ПРЕДУПРЕЖДЕНИЕ"));
}

TEST(ReportStability, BoundaryCoefficientPrintsWarning) {
    Params p;
    p.v["a"] = 1.0;  // |z| = 1: процесс не затухает
    const Model11 model{p};
    std::ostringstream out;
    EXPECT_FALSE(reportStability(model, out));
    EXPECT_THAT(out.str(), HasSubstr("ПРЕДУПРЕЖДЕНИЕ"));
}

// Заглушка модели: предупреждение зависит только от ответа isStable().
TEST(ReportStability, WarningFollowsModelVerdictOnly) {
    MockModel stableModel;
    MockModel unstableModel;
    EXPECT_CALL(stableModel, isStable(_)).WillOnce(DoAll(SetArgReferee<0>("stable info"), Return(true)));
    EXPECT_CALL(unstableModel, isStable(_)).WillOnce(DoAll(SetArgReferee<0>("bad info"), Return(false)));

    std::ostringstream okOut;
    std::ostringstream badOut;
    EXPECT_TRUE(reportStability(stableModel, okOut));
    EXPECT_FALSE(reportStability(unstableModel, badOut));

    EXPECT_THAT(okOut.str(), HasSubstr("stable info"));
    EXPECT_THAT(okOut.str(), Not(HasSubstr("ПРЕДУПРЕЖДЕНИЕ")));
    EXPECT_THAT(badOut.str(), HasSubstr("bad info"));
    EXPECT_THAT(badOut.str(), HasSubstr("ПРЕДУПРЕЖДЕНИЕ"));
}

}  // namespace
