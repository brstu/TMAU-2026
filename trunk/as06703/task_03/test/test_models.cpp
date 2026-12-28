#include "models.h"

#include <gtest/gtest.h>

#include <cmath>

TEST(Model14Test, ComputesNextStep) {
    Model14 m(0.5, 1.0);
    EXPECT_NEAR(m.nextStep(2.0, 0.0, 3.0, 1.0, 0.1), 3.0, 1e-12);
}

TEST(Model26Test, ZeroStateZeroInput) {
    Model26 m(0.1, 0.2, 0.5);
    EXPECT_DOUBLE_EQ(m.nextStep(0.0, 0.0, 0.0, 0.0, 0.1), 0.0);
}

TEST(Model26Test, BoundaryValues) {
    Model26 m(0.1, 0.2, 0.5);
    const double expected = 0.1 * 1.0 - 0.2 * 1.0 + 0.5 * 4.0;
    EXPECT_NEAR(m.nextStep(1.0, 1.0, 2.0, 0.0, 0.1), expected, 1e-12);
}

TEST(Model38Test, EulerStepMatchesAnalytical) {
    Model38 m(1.0, 0.0, 0.0);
    double y = 1.0;
    const double dt = 0.01;
    for (int i = 0; i < 10; ++i) {
        y = m.nextStep(y, 0.0, 0.0, 0.0, dt);
    }
    EXPECT_NEAR(y, std::exp(-1.0 * dt * 10), 1e-3);
}