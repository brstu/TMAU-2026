#include <gtest/gtest.h>

#include <cmath>

#include "../src/diff_model.hpp"
#include "../src/linear_model.hpp"
#include "../src/nonlinear_model.hpp"

// Ручной расчёт модели 1.7 (a=0.7, b1=0.5, b2=0.2, b3=0.1) при u = 1:
//   y1 = 0.7*0 + 0.5*1 + 0.2*0 + 0.1*0 = 0.5
//   y2 = 0.7*0.5 + 0.5*1 + 0.2*1 + 0.1*0 = 1.05
//   y3 = 0.7*1.05 + 0.5*1 + 0.2*1 + 0.1*1 = 1.535
TEST(LinearModel17Test, HandCalculatedSteps) {
    LinearModel17 model;
    EXPECT_NEAR(model.step(1.0), 0.5, 1e-12);
    EXPECT_NEAR(model.step(1.0), 1.05, 1e-12);
    EXPECT_NEAR(model.step(1.0), 1.535, 1e-12);
}

// Импульс: после первого такта u = 0, но вход помнит два прошлых значения.
TEST(LinearModel17Test, ImpulseInput) {
    LinearModel17 model;
    EXPECT_NEAR(model.step(1.0), 0.5, 1e-12);
    EXPECT_NEAR(model.step(0.0), 0.55, 1e-12);
    EXPECT_NEAR(model.step(0.0), 0.485, 1e-12);
}

TEST(LinearModel17Test, ResetRestoresInitialState) {
    LinearModel17 model;
    model.step(1.0);
    model.step(1.0);
    model.reset();
    EXPECT_NEAR(model.step(1.0), 0.5, 1e-12);
}

TEST(LinearModel17Test, NonZeroStart) {
    LinearModel17 model(0.7, 0.5, 0.2, 0.1, 1.0);
    EXPECT_NEAR(model.get_y(), 1.0, 1e-12);
    // y1 = 0.7*1 + 0.5*1 = 1.2
    EXPECT_NEAR(model.step(1.0), 1.2, 1e-12);
}

TEST(LinearModel17Test, CoefficientAccessors) {
    LinearModel17 model(0.6, 0.4, 0.15, 0.05);
    EXPECT_DOUBLE_EQ(model.get_a(), 0.6);
    EXPECT_DOUBLE_EQ(model.get_b1(), 0.4);
    EXPECT_DOUBLE_EQ(model.get_b2(), 0.15);
    EXPECT_DOUBLE_EQ(model.get_b3(), 0.05);
}

// При постоянном u = 1 установившееся значение
// y_inf = (b1 + b2 + b3) / (1 - a) = 0.8 / 0.3.
TEST(LinearModel17Test, ConvergesToSteadyState) {
    LinearModel17 model;
    for (int i = 0; i < 100; ++i) {
        model.step(1.0);
    }
    EXPECT_NEAR(model.get_y(), 0.8 / 0.3, 1e-9);
}

// Модель 2.1: y1 = 0.5*0 - 0.05*0 + 0.8*1 + 0.2*sin(0) = 0.8.
TEST(NonlinearModel21Test, HandCalculatedSteps) {
    NonlinearModel21 model;
    EXPECT_NEAR(model.step(1.0), 0.8, 1e-12);

    // y2 = 0.5*0.8 - 0.05*0 + 0.8*1 + 0.2*sin(1)
    const double y2 = 0.5 * 0.8 + 0.8 + 0.2 * std::sin(1.0);
    EXPECT_NEAR(model.step(1.0), y2, 1e-12);

    // y3 = 0.5*y2 - 0.05*0.8^2 + 0.8 + 0.2*sin(1)
    const double y3 = 0.5 * y2 - 0.05 * 0.8 * 0.8 + 0.8 +
                      0.2 * std::sin(1.0);
    EXPECT_NEAR(model.step(1.0), y3, 1e-12);
}

TEST(NonlinearModel21Test, ResetRestoresInitialState) {
    NonlinearModel21 model(0.5, 0.05, 0.8, 0.2, 0.4);
    model.step(0.5);
    model.reset();
    EXPECT_NEAR(model.get_y(), 0.4, 1e-12);
}

TEST(NonlinearModel21Test, CoefficientAccessors) {
    NonlinearModel21 model(0.6, 0.04, 0.7, 0.1);
    EXPECT_DOUBLE_EQ(model.get_a(), 0.6);
    EXPECT_DOUBLE_EQ(model.get_b(), 0.04);
    EXPECT_DOUBLE_EQ(model.get_c(), 0.7);
    EXPECT_DOUBLE_EQ(model.get_d(), 0.1);
}

// Модель 3.5 (b=1, dt=0.1), Эйлер: y1 = 0 + 0.1*sin(1).
TEST(DiffModel35Test, EulerHandCalculated) {
    DiffModel35 model;
    EXPECT_NEAR(model.step(1.0), 0.1 * std::sin(1.0), 1e-12);
    EXPECT_NEAR(model.step(1.0), 0.2 * std::sin(1.0), 1e-12);
}

// При постоянном u приращение постоянно, поэтому y растёт линейно.
TEST(DiffModel35Test, ConstantInputGivesLinearGrowth) {
    DiffModel35 model;
    for (int i = 0; i < 100; ++i) {
        model.step(0.2);
    }
    EXPECT_NEAR(model.get_y(), 100.0 * 0.1 * std::sin(0.2), 1e-9);
}

TEST(DiffModel35Test, ResetAndAccessors) {
    DiffModel35 model(2.0, 0.2, 0.5);
    model.step(1.0);
    model.reset();
    EXPECT_NEAR(model.get_y(), 0.5, 1e-12);
    EXPECT_DOUBLE_EQ(model.get_b(), 2.0);
    EXPECT_DOUBLE_EQ(model.get_dt(), 0.2);
}
