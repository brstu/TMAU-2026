/**
 * @file test_models.cpp
 * @brief Тесты моделей объектов управления варианта 4.
 */

#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <string>

#include "DiffEqModel.h"
#include "LinearModel.h"
#include "NonLinearModel.h"
#include "test_config.h"

/**
 * @brief На первом такте скачок управления не создаёт импульса.
 */
TEST(LinearModelTest, FirstStepIgnoresAbsoluteInput) {
    LinearModel model(0.5, 1.0, 0.0, 1.0);
    model.step(2.0);
    EXPECT_DOUBLE_EQ(model.getY(), 0.0);
    model.step(4.0);
    EXPECT_DOUBLE_EQ(model.getY(), 2.0);
}

/**
 * @brief Без управления выход затухает с коэффициентом a.
 */
TEST(LinearModelTest, DecaysWithoutInput) {
    LinearModel model(0.5, 1.0, 4.0, 1.0);
    model.step(0.0);
    EXPECT_DOUBLE_EQ(model.getY(), 2.0);
    model.step(0.0);
    EXPECT_DOUBLE_EQ(model.getY(), 1.0);
}

/**
 * @brief Модель 2.6 воспроизводит кубическое уравнение.
 */
TEST(NonLinearModelTest, MatchesDifferenceEquation) {
    NonLinearModel model(0.01, 0.5, 1.0, 2.0, 1.0);
    model.step(3.0);
    // y1 = 0.01*8 - 0.5*2 + 1*9 = 8.08
    EXPECT_TRUE(closeTo(model.getY(), 8.08, 1e-12));
    model.step(0.0);
    // y2 = 0.01*8.08^3 - 0.5*2 + 0 = 5.275... - 1
    const double expected = 0.01 * 8.08 * 8.08 * 8.08 - 0.5 * 2.0;
    EXPECT_TRUE(closeTo(model.getY(), expected, 1e-12));
}

/**
 * @brief Модель 3.8 делает один шаг явного метода Эйлера.
 */
TEST(DiffEqModelTest, EulerStep) {
    DiffEqModel model(1.0, 0.0, 1.0, 0.0, 0.1);
    model.step(1.0);
    EXPECT_TRUE(closeTo(model.getY(), 0.1, 1e-12));
    model.step(0.0);
    // y2 = 0.1 + 0.1*(-0.1) = 0.09
    EXPECT_TRUE(closeTo(model.getY(), 0.09, 1e-12));
}

/**
 * @brief Квадратичный коэффициент влияет на шаг модели 3.8.
 */
TEST(DiffEqModelTest, QuadraticTermIsApplied) {
    DiffEqModel model(0.0, 1.0, 0.0, 2.0, 0.5);
    model.step(0.0);
    // y1 = 2 + 0.5*(-4) = 0
    EXPECT_TRUE(closeTo(model.getY(), 0.0, 1e-12));
}

/**
 * @brief Все модели возвращают осмысленное имя.
 */
TEST(ModelTest, NamesAreNotEmpty) {
    LinearModel linear(0.5, 1.0, 0.0, 1.0);
    NonLinearModel nonLinear(0.1, 0.2, 1.0, 0.0, 1.0);
    DiffEqModel diffEq(1.0, 0.1, 1.0, 0.0, 0.1);

    const std::string linearName = linear.getName();
    const std::string nonLinearName = nonLinear.getName();
    const std::string diffEqName = diffEq.getName();

    EXPECT_NE(linearName.find("1.4"), std::string::npos);
    EXPECT_NE(nonLinearName.find("2.6"), std::string::npos);
    EXPECT_NE(diffEqName.find("3.8"), std::string::npos);
}

/**
 * @brief Параметры для проверки затухания линейной модели.
 */
struct LinearDecayCase {
    double a;      ///< коэффициент a.
    double y0;     ///< начальное состояние.
    int steps;     ///< число тактов.
    double expected; ///< ожидаемое состояние.
};

/**
 * @brief Параметризованный тест затухания линейной модели.
 */
class LinearDecayTest : public ::testing::TestWithParam<LinearDecayCase> {};

TEST_P(LinearDecayTest, MatchesPowerOfA) {
    const LinearDecayCase& testCase = GetParam();
    LinearModel model(testCase.a, 1.0, testCase.y0, 1.0);
    for (int i = 0; i < testCase.steps; ++i) {
        model.step(0.0);
    }
    EXPECT_TRUE(closeTo(model.getY(), testCase.expected, 1e-12));
}

INSTANTIATE_TEST_SUITE_P(
    LinearModel,
    LinearDecayTest,
    ::testing::Values(
        LinearDecayCase{0.5, 8.0, 3, 1.0},
        LinearDecayCase{0.0, 5.0, 1, 0.0},
        LinearDecayCase{-0.5, 4.0, 2, 1.0},
        LinearDecayCase{0.9, 1.0, 10, std::pow(0.9, 10)}),
    [](const ::testing::TestParamInfo<LinearDecayCase>& info) {
        return "case" + std::to_string(info.index);
    });

/**
 * @brief Параметры для проверки первого такта моделей.
 */
struct FirstStepCase {
    double y0;  ///< начальное состояние.
    double u;   ///< первое управление.
};

/**
 * @brief Параметризованный тест: первый такт всегда конечен.
 */
class FirstStepTest : public ::testing::TestWithParam<FirstStepCase> {};

TEST_P(FirstStepTest, ProducesFiniteState) {
    const FirstStepCase& testCase = GetParam();
    LinearModel linear(0.9, 0.2, testCase.y0, 1.0);
    DiffEqModel diffEq(1.0, 0.05, 1.0, testCase.y0, 0.1);

    linear.step(testCase.u);
    diffEq.step(testCase.u);

    EXPECT_TRUE(finite(linear.getY()));
    EXPECT_TRUE(finite(diffEq.getY()));
}

INSTANTIATE_TEST_SUITE_P(
    Models,
    FirstStepTest,
    ::testing::Values(
        FirstStepCase{0.0, 0.0},
        FirstStepCase{1.0, -2.0},
        FirstStepCase{-3.0, 5.0}),
    [](const ::testing::TestParamInfo<FirstStepCase>& info) {
        return "case" + std::to_string(info.index);
    });
