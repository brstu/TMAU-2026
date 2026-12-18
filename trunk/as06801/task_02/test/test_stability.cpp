// Тесты модуля анализа устойчивости (StabilityAnalyzer) и вывода предупреждения (reportStability).
#include <gtest/gtest.h>

#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "DiffEquations.h"
#include "LinearModels.h"
#include "NonLinearModels.h"
#include "Simulation.h"
#include "StabilityAnalyzer.h"
#include "test_utils.hpp"

using ::testing::HasSubstr;
using ::testing::Not;
using ::testing::Return;

namespace {

// ------------------------------------------------ модель 1.1: корень z = a

struct FirstOrderCase {
    double a;
    StabilityStatus status;
};

class FirstOrderStability : public ::testing::TestWithParam<FirstOrderCase> {};

// z - a = 0, z = a. Устойчива при |a| < 1; на границе |a| = 1 процесс не затухает.
TEST_P(FirstOrderStability, MatchesAnalyticCriterion) {
    const auto [a, status] = GetParam();
    const StabilityReport report = StabilityAnalyzer::analyze({a});
    EXPECT_EQ(report.status, status) << "a = " << a;
    EXPECT_EQ(report.isStable(), status == StabilityStatus::Stable) << "a = " << a;
}

INSTANTIATE_TEST_SUITE_P(Z_plane, FirstOrderStability, ::testing::Values(
    FirstOrderCase{0.0, StabilityStatus::Stable},
    FirstOrderCase{0.5, StabilityStatus::Stable},
    FirstOrderCase{-0.5, StabilityStatus::Stable},
    FirstOrderCase{0.999, StabilityStatus::Stable},
    FirstOrderCase{-0.999, StabilityStatus::Stable},
    FirstOrderCase{1.0, StabilityStatus::Boundary},
    FirstOrderCase{-1.0, StabilityStatus::Boundary},
    FirstOrderCase{1.001, StabilityStatus::Unstable},
    FirstOrderCase{-1.001, StabilityStatus::Unstable},
    FirstOrderCase{2.0, StabilityStatus::Unstable}));

TEST(StabilityAnalyzer, FirstOrderRootEqualsA) {
    const StabilityReport report = StabilityAnalyzer::analyze({0.8});
    ASSERT_EQ(report.roots.size(), 1u);
    EXPECT_NEAR(report.roots[0].real(), 0.8, 1e-12);
    EXPECT_NEAR(report.roots[0].imag(), 0.0, 1e-12);
    EXPECT_NEAR(report.spectralRadius, 0.8, 1e-12);
}

// ------------------------------------------------ старшие порядки

struct HighOrderCase {
    std::vector<double> feedback;
    double radius;  // эталонный спектральный радиус (numpy.roots)
    StabilityStatus status;
};

class HighOrderStability : public ::testing::TestWithParam<HighOrderCase> {};

TEST_P(HighOrderStability, SpectralRadiusAndVerdict) {
    const auto& [feedback, radius, status] = GetParam();
    const StabilityReport report = StabilityAnalyzer::analyze(feedback);
    EXPECT_EQ(report.roots.size(), feedback.size());
    EXPECT_NEAR(report.spectralRadius, radius, 1e-6);
    EXPECT_EQ(report.status, status);
}

INSTANTIATE_TEST_SUITE_P(Z_plane, HighOrderStability, ::testing::Values(
    HighOrderCase{{0.5, 0.2}, 0.762348, StabilityStatus::Stable},         // вещественные корни
    HighOrderCase{{0.0, -0.25}, 0.5, StabilityStatus::Stable},            // комплексные корни ±0.5i
    HighOrderCase{{0.0, -0.99}, 0.994987, StabilityStatus::Stable},       // комплексные, у границы
    HighOrderCase{{0.0, -1.0}, 1.0, StabilityStatus::Boundary},           // комплексные на |z| = 1
    HighOrderCase{{0.5, 0.6}, 1.063941, StabilityStatus::Unstable},
    HighOrderCase{{1.0, 0.5}, 1.366025, StabilityStatus::Unstable},
    HighOrderCase{{0.5, 0.2, 0.1}, 0.864913, StabilityStatus::Stable},    // 3-й порядок
    HighOrderCase{{0.5, 0.2, 0.4}, 1.051758, StabilityStatus::Unstable}));

TEST(StabilityAnalyzer, ModelWithoutFeedbackHasNoRoots) {
    const StabilityReport report = StabilityAnalyzer::analyze({});
    EXPECT_TRUE(report.roots.empty());
    EXPECT_DOUBLE_EQ(report.spectralRadius, 0.0);
    EXPECT_TRUE(report.isStable());
    EXPECT_THAT(report.message(), HasSubstr("не содержит корней"));
}

TEST(StabilityAnalyzer, NonFiniteCoefficientsAreRejected) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    EXPECT_THROW(StabilityAnalyzer::analyze({nan}), std::invalid_argument);
    EXPECT_THROW(StabilityAnalyzer::analyze({0.5, inf}), std::invalid_argument);
}

TEST(StabilityAnalyzer, OverflowingRootsAreUnstable) {
    const StabilityReport report = StabilityAnalyzer::analyze({1e308, 1e308});
    EXPECT_EQ(report.status, StabilityStatus::Unstable);
}

// ------------------------------------------------ текст отчёта

TEST(StabilityReport, MessageListsRootsAndVerdict) {
    const std::string stable = StabilityAnalyzer::analyze({0.5, 0.2}).message();
    EXPECT_THAT(stable, HasSubstr("z1 = "));
    EXPECT_THAT(stable, HasSubstr("z2 = "));
    EXPECT_THAT(stable, HasSubstr("|z1| = "));
    EXPECT_THAT(stable, HasSubstr("асимптотически устойчива"));
}

TEST(StabilityReport, MessageDescribesBoundaryAndUnstableCases) {
    EXPECT_THAT(StabilityAnalyzer::analyze({1.0}).message(), HasSubstr("на границе устойчивости"));
    EXPECT_THAT(StabilityAnalyzer::analyze({1.5}).message(), HasSubstr("неустойчива"));
}

TEST(StabilityReport, ComplexRootIsPrintedWithSign) {
    EXPECT_THAT(StabilityAnalyzer::analyze({0.0, -0.25}).message(), HasSubstr(" - 0.5000i"));
    EXPECT_THAT(StabilityAnalyzer::analyze({0.0, -0.25}).message(), HasSubstr(" + 0.5000i"));
}

// ------------------------------------------------ Model::isStable

class Model11Stability : public ::testing::TestWithParam<FirstOrderCase> {};

TEST_P(Model11Stability, UsesCoefficientA) {
    const auto [a, status] = GetParam();
    const FirstOrderModel model(a, 0.5);
    EXPECT_EQ(model.isStable(), status == StabilityStatus::Stable) << "a = " << a;
    EXPECT_FALSE(model.stabilityInfo().empty());
}

INSTANTIATE_TEST_SUITE_P(Z_plane, Model11Stability, ::testing::Values(
    FirstOrderCase{0.9, StabilityStatus::Stable},
    FirstOrderCase{-0.9, StabilityStatus::Stable},
    FirstOrderCase{1.0, StabilityStatus::Boundary},
    FirstOrderCase{1.5, StabilityStatus::Unstable},
    FirstOrderCase{-1.5, StabilityStatus::Unstable}));

// Для моделей 2.3 и 3.5 проверка не применима: процесс считается допустимым.
TEST(ModelStability, NonlinearAndDifferentialModelsAreNotAnalyzed) {
    const DeadZoneModel nonlinear(0.8, 0.5, 0.3);
    const SineDriveModel differential(1.0, 0.1);
    EXPECT_TRUE(nonlinear.isStable());
    EXPECT_TRUE(differential.isStable());
    EXPECT_THAT(nonlinear.stabilityInfo(), HasSubstr("не предусмотрена"));
    EXPECT_THAT(differential.stabilityInfo(), HasSubstr("не предусмотрена"));
}

// ------------------------------------------------ предупреждение в консоли

TEST(ReportStability, StableModelPrintsNoWarning) {
    std::ostringstream out;
    EXPECT_TRUE(reportStability(FirstOrderModel(0.8, 0.5), out));
    EXPECT_THAT(out.str(), HasSubstr("Устойчивость:"));
    EXPECT_THAT(out.str(), Not(HasSubstr("ПРЕДУПРЕЖДЕНИЕ")));
}

TEST(ReportStability, UnstableModelPrintsWarning) {
    std::ostringstream out;
    EXPECT_FALSE(reportStability(FirstOrderModel(1.5, 0.5), out));
    EXPECT_THAT(out.str(), HasSubstr("ПРЕДУПРЕЖДЕНИЕ"));
}

TEST(ReportStability, BoundaryCoefficientPrintsWarning) {
    std::ostringstream out;
    EXPECT_FALSE(reportStability(FirstOrderModel(1.0, 0.5), out));
    EXPECT_THAT(out.str(), HasSubstr("ПРЕДУПРЕЖДЕНИЕ"));
}

// Заглушка модели: предупреждение зависит только от ответа isStable().
TEST(ReportStability, WarningFollowsModelVerdictOnly) {
    MockModel stableModel;
    MockModel unstableModel;
    EXPECT_CALL(stableModel, isStable()).WillOnce(Return(true));
    EXPECT_CALL(stableModel, stabilityInfo()).WillOnce(Return("stable info"));
    EXPECT_CALL(unstableModel, isStable()).WillOnce(Return(false));
    EXPECT_CALL(unstableModel, stabilityInfo()).WillOnce(Return("bad info"));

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
