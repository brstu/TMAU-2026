#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>

#include "LinearModel19.h"
#include "NonlinearModel21.h"
#include "ODEModel33.h"

TEST(PlantModelsTest, Linear19StepAndResetMatchFormula) {
    LinearModel19 model(0.5, 0.2, 0.1, 1.0);
    EXPECT_DOUBLE_EQ(model.step(1.0), 1.0);
    EXPECT_DOUBLE_EQ(model.step(1.0), 1.5);
    EXPECT_DOUBLE_EQ(model.step(1.0), 1.95);

    model.reset();
    EXPECT_DOUBLE_EQ(model.step(1.0), 1.0);
    EXPECT_EQ(model.csvName(), "Model_1_9");
}

TEST(PlantModelsTest, Nonlinear21StepAndResetMatchFormula) {
    NonlinearModel21 model(0.5, 0.1, 1.0, 0.5);
    const double y1 = model.step(1.0);
    EXPECT_DOUBLE_EQ(y1, 1.0);

    const double y2 = model.step(1.0);
    EXPECT_NEAR(y2, 0.5 * 1.0 - 0.0 + 1.0 + 0.5 * std::sin(1.0), 1.0e-9);

    model.reset();
    EXPECT_DOUBLE_EQ(model.step(1.0), 1.0);
    EXPECT_EQ(model.csvName(), "Model_2_1");
}

TEST(PlantModelsTest, Ode33ValidatesTimeStepAndIntegratesByEuler) {
    EXPECT_THROW(ODEModel33(1.0, 1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(ODEModel33(1.0, 1.0, -0.1), std::invalid_argument);

    ODEModel33 model(1.0, 2.0, 0.1, 0.0);
    EXPECT_DOUBLE_EQ(model.timeStep(), 0.1);
    EXPECT_NEAR(model.step(10.0), 2.0, 1.0e-9);
    EXPECT_NEAR(model.step(10.0), 3.8, 1.0e-9);

    model.reset();
    EXPECT_NEAR(model.step(10.0), 2.0, 1.0e-9);
    EXPECT_EQ(model.csvName(), "Model_3_3");
}
