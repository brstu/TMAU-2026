#include <gtest/gtest.h>
#include "models.h"

#include <cmath>
#include <tuple>

// ============================================================
// Model 1.4: y(t+1) = a*y(t) + b*(u(t) - u(t-1))
// ============================================================

class Model14ParamTest
    : public ::testing::TestWithParam<std::tuple<double, double, double>> {
protected:
    double a = 0.0, b = 0.0, y0 = 0.0;
    void SetUp() override {
        std::tie(a, b, y0) = GetParam();
    }
};

TEST_P(Model14ParamTest, StepResponseFirstSteps) {
    Model14 model(a, b);
    StepInput signal(1.0);

    model.initialize(0.0, y0);

    // tau=0: y(1) = a*y0 + b*(1 - 0) = a*y0 + b
    double y1 = model.advance(0, 1.0, 1.0);
    EXPECT_NEAR(y1, a * y0 + b, 1e-12);

    // tau=1: y(2) = a*y1 + b*(1 - 1) = a*y1
    double y2 = model.advance(1, 1.0, 1.0);
    EXPECT_NEAR(y2, a * y1, 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    Model14Values,
    Model14ParamTest,
    ::testing::Values(
        std::make_tuple(0.5, 1.0, 0.0),
        std::make_tuple(0.5, 1.0, 1.0),
        std::make_tuple(0.9, 2.0, 0.0),
        std::make_tuple(-0.5, 1.0, 0.0)
    )
);

// ============================================================
// Model 2.6: y(t+1) = a1*y(t)^3 - a2*y(t-1) + b*u(t)^2
// ============================================================

class Model26ParamTest
    : public ::testing::TestWithParam<std::tuple<double, double, double, double>> {
protected:
    double a1 = 0.0, a2 = 0.0, b = 0.0, u = 0.0;
    void SetUp() override {
        std::tie(a1, a2, b, u) = GetParam();
    }
};

TEST_P(Model26ParamTest, ZeroStateZeroInput) {
    Model26 model(a1, a2, b);
    model.initialize(0.0, 0.0);
    double y1 = model.advance(0, 0.0, 1.0);
    EXPECT_DOUBLE_EQ(y1, 0.0);
}

TEST_P(Model26ParamTest, BoundaryValues) {
    // y(-1)=1, y(0)=1, u=задан => y(1) = a1*1 - a2*1 + b*u^2
    Model26 model(a1, a2, b);
    model.initialize(1.0, 1.0);
    double y1 = model.advance(0, u, 1.0);
    EXPECT_NEAR(y1, a1 - a2 + b * u * u, 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    Model26Values,
    Model26ParamTest,
    ::testing::Values(
        std::make_tuple(0.1, 0.2, 0.5, 0.0),
        std::make_tuple(0.1, 0.2, 0.5, 1.0),
        std::make_tuple(0.0, 0.0, 1.0, 2.0),
        std::make_tuple(1.0, 1.0, 1.0, 1.0)
    )
);

// ============================================================
// Model 3.8: dy/dt = -a1*y - a2*y^2 + b*u (Euler)
// ============================================================

TEST(Model38Test, ZeroStateZeroInput) {
    Model38 model(0.5, 0.1, 1.0);
    model.initialize(0.0, 0.0);
    double y1 = model.advance(0, 0.0, 0.1);
    EXPECT_DOUBLE_EQ(y1, 0.0);
}

TEST(Model38Test, EulerStepApproximatesAnalytical) {
    // a2 = 0, u = 0 => dy/dt = -a1*y => y(t) = y0*exp(-a1*t)
    Model38 model(1.0, 0.0, 0.0);
    model.initialize(0.0, 1.0);

    const double dt = 0.01;
    double y = 1.0;
    for (int i = 0; i < 10; ++i) {
        y = model.advance(i, 0.0, dt);
    }

    double analytical = std::exp(-1.0 * dt * 10);
    EXPECT_NEAR(y, analytical, 0.001);
}