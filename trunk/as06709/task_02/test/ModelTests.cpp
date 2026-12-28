#include <gtest/gtest.h>

#include "DifferentialModel35.h"
#include "LinearModel17.h"
#include "NonlinearModel21.h"

#include <cmath>

TEST(LinearModel17Test, CalculatesKnownValue) {
    LinearModel17 model(0.5, 2.0, 3.0, 4.0);
    EXPECT_DOUBLE_EQ(model.step(1.0, 1.0), 2.0);
    EXPECT_DOUBLE_EQ(model.step(2.0, 1.0), 8.0);
    EXPECT_DOUBLE_EQ(model.step(3.0, 1.0), 20.0);
}

TEST(LinearModel17Test, ResetRestoresInitialState) {
    LinearModel17 model(0.5, 1.0, 0.0, 0.0);
    model.step(2.0, 1.0);
    model.reset();
    EXPECT_DOUBLE_EQ(model.step(0.0, 1.0), 0.0);
}

TEST(LinearModel17Test, ZeroInputAndZeroStateRemainAtRest) {
    LinearModel17 model(0.8, 1.0, 1.0, 1.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0, 1.0), 0.0);
    }
}

TEST(NonlinearModel21Test, CalculatesKnownValue) {
    NonlinearModel21 model(0.5, 0.2, 2.0, 0.0);
    EXPECT_DOUBLE_EQ(model.step(1.0, 1.0), 2.0);
    EXPECT_DOUBLE_EQ(model.step(0.0, 1.0), 1.0);
}

TEST(NonlinearModel21Test, ZeroInputAndZeroStateRemainAtRest) {
    NonlinearModel21 model(0.7, 0.3, 1.2, 0.4);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0, 1.0), 0.0);
    }
}

TEST(DifferentialModel35Test, EulerStepMatchesFormula) {
    DifferentialModel35 model(2.0);
    const double dt = 0.25;
    EXPECT_NEAR(model.step(0.5, dt), dt * 2.0 * std::sin(0.5), 1e-12);
}

TEST(DifferentialModel35Test, AccumulatesEulerSteps) {
    DifferentialModel35 model(1.5);
    const double dt = 0.1;
    const double expected = 3.0 * dt * 1.5 * std::sin(0.4);
    for (int i = 0; i < 2; ++i) {
        model.step(0.4, dt);
    }
    EXPECT_NEAR(model.step(0.4, dt), expected, 1e-12);
}

TEST(DifferentialModel35Test, ResetRestoresInitialState) {
    DifferentialModel35 model(1.0);
    model.step(1.0, 0.5);
    model.reset();
    EXPECT_DOUBLE_EQ(model.step(0.0, 0.5), 0.0);
}
