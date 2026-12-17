#include <gtest/gtest.h>

#include <cmath>

#include "models.hpp"


TEST(Models, LinearStepResponseHandCalculated) {
    // a1 = 0.5, a2 = 0.2, a3 = 0.1, b = 1, u = 1
    // y1 = 1; y2 = 0.5*1 + 1 = 1.5; y3 = 0.5*1.5 + 0.2*1 + 1 = 1.95
    LinearModel16 model(0.5, 0.2, 0.1, 1.0);

    EXPECT_NEAR(model.step(1.0), 1.0, 1e-12);
    EXPECT_NEAR(model.step(1.0), 1.5, 1e-12);
    EXPECT_NEAR(model.step(1.0), 1.95, 1e-12);
    EXPECT_DOUBLE_EQ(model.output(), 1.95);
}

TEST(Models, NonlinearStepResponseHandCalculated) {
    // a = 0.8, b = 0.5, u = 1: y1 = 0.5; y2 = 0.8*tanh(0.5) + 0.5
    NonlinearModel210 model(0.8, 0.5);

    EXPECT_NEAR(model.step(1.0), 0.5, 1e-12);
    EXPECT_NEAR(model.step(1.0), 0.8 * std::tanh(0.5) + 0.5, 1e-12);
}

TEST(Models, DiffModelWithoutInputMatchesLab1) {
    // a = 0.5, dt = 0.1, y0 = 1: y1 = 1 - 0.05 = 0.95; y2 = 0.95 - 0.05*0.9025
    DiffModel34 model(0.5, 0.1, 1.0);

    EXPECT_NEAR(model.step(0.0), 0.95, 1e-12);
    EXPECT_NEAR(model.step(0.0), 0.904875, 1e-12);
}

TEST(Models, DiffModelReactsToInput) {
    // a = 0.5, dt = 0.1, y0 = 1, u = 2: y1 = 1 + 0.1*(-0.5 + 2) = 1.15
    DiffModel34 model(0.5, 0.1, 1.0);

    EXPECT_NEAR(model.step(2.0), 1.15, 1e-12);
    EXPECT_DOUBLE_EQ(model.output(), 1.15);
}

TEST(Models, SampleTime) {
    EXPECT_DOUBLE_EQ(LinearModel16(0.5, 0.2, 0.1, 1.0).sampleTime(), 1.0);
    EXPECT_DOUBLE_EQ(NonlinearModel210(0.8, 0.5).sampleTime(), 1.0);
    EXPECT_DOUBLE_EQ(DiffModel34(0.5, 0.25, 1.0).sampleTime(), 0.25);
}

TEST(Models, Names) {
    EXPECT_EQ(LinearModel16(0.5, 0.2, 0.1, 1.0).name(), "Model 1.6");
    EXPECT_EQ(NonlinearModel210(0.8, 0.5).name(), "Model 2.10");
    EXPECT_EQ(DiffModel34(0.5, 0.1, 1.0).name(), "Model 3.4");
}

TEST(Models, ZeroInputAndZeroStateIsRest) {
    LinearModel16 linear(0.5, 0.2, 0.1, 1.0);
    NonlinearModel210 nonlinear(0.8, 0.5);
    DiffModel34 diff(0.5, 0.1, 0.0);

    for (int i = 0; i < 20; ++i) {
        EXPECT_DOUBLE_EQ(linear.step(0.0), 0.0);
        EXPECT_DOUBLE_EQ(nonlinear.step(0.0), 0.0);
        EXPECT_DOUBLE_EQ(diff.step(0.0), 0.0);
    }
}
