/**
 * @file test_models.cpp
 * @brief Модульные тесты математических моделей объектов управления (Вариант 14).
 */

#include <gtest/gtest.h>

#include "../src/models.h"

TEST(LinearModel1_4Test, StepResponseMatchesDifferenceEquation) {
    LinearModel1_4 model(0.8, 0.2);

    // Первый такт: 0.8*0 + 0.2*(1 - 0) = 0.2
    EXPECT_NEAR(model.step(1.0, 0.1), 0.2, 1e-12);

    // Второй такт: 0.8*0.2 + 0.2*(1 - 1) = 0.16
    EXPECT_NEAR(model.step(1.0, 0.1), 0.16, 1e-12);
    EXPECT_NEAR(model.getOutput(), 0.16, 1e-12);
}

TEST(LinearModel1_4Test, ResetRestoresInitialState) {
    LinearModel1_4 model(0.8, 0.2);
    model.step(2.0, 0.1);
    model.reset(1.5);

    EXPECT_NEAR(model.getOutput(), 1.5, 1e-12);
    // После сброса история управления обнулена: y = 0.8*1.5 + 0.2*(1 - 0)
    EXPECT_NEAR(model.step(1.0, 0.1), 1.4, 1e-12);
}

TEST(NonlinearModel2_8Test, StepResponseMatchesNonlinearEquation) {
    NonlinearModel2_8 model(0.5, 0.3, 0.1);

    // Первый такт: 0.5*0*(1-0) + 0.3*1 + 0.1*sin(0*1) = 0.3
    EXPECT_NEAR(model.step(1.0, 0.1), 0.3, 1e-12);

    // Второй такт: 0.5*0.3*(1-0.3) + 0.3*1 + 0.1*sin(0*1) = 0.405
    const double expected = 0.5 * 0.3 * (1.0 - 0.3) + 0.3;
    EXPECT_NEAR(model.step(1.0, 0.1), expected, 1e-12);
}

TEST(NonlinearModel2_8Test, ResetRestoresInitialState) {
    NonlinearModel2_8 model(0.5, 0.3, 0.1);
    model.step(1.0, 0.1);
    model.reset(0.25);

    EXPECT_NEAR(model.getOutput(), 0.25, 1e-12);
    // Первый такт после сброса: 0.5*0.25*(1-0.25) + 0.3*0 + 0.1*sin(0*0) = 0.09375
    EXPECT_NEAR(model.step(0.0, 0.1), 0.09375, 1e-12);
}

TEST(DiffModel3_2Test, EulerIntegrationMatchesFormula) {
    DiffModel3_2 model(0.5);

    // Первый такт: 0 + 0.1*0.5*1 = 0.05
    EXPECT_NEAR(model.step(1.0, 0.1), 0.05, 1e-12);
    // Второй такт: 0.05 + 0.1*0.5*1 = 0.1
    EXPECT_NEAR(model.step(1.0, 0.1), 0.1, 1e-12);
    EXPECT_NEAR(model.getOutput(), 0.1, 1e-12);
}

TEST(DiffModel3_2Test, ResetRestoresInitialState) {
    DiffModel3_2 model(0.5);
    model.step(1.0, 0.1);
    model.reset(2.0);

    EXPECT_NEAR(model.getOutput(), 2.0, 1e-12);
    EXPECT_NEAR(model.step(-1.0, 0.1), 1.95, 1e-12);
}
