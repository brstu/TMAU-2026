#include <gtest/gtest.h>
#include <sstream>
#include "DifferentialModel.h"

TEST(DifferentialModelTests, UsesExplicitEulerStep) {
    DifferentialModel model(0.5, 0.1);
    model.reset();
    EXPECT_NEAR(model.nextStep(123.0, 0.1), 0.95, 1e-12);
    EXPECT_NEAR(model.nextStep(-999.0, 0.1), 0.9025, 1e-12);
}

TEST(DifferentialModelTests, ResetRestoresInitialValueOne) {
    DifferentialModel model;
    model.nextStep(0.0, model.timeStep());
    model.reset();
    EXPECT_DOUBLE_EQ(model.getOutput(), 1.0);
}

TEST(DifferentialModelTests, ReportsConfiguredTimeStep) {
    DifferentialModel model(1.0, 0.025);
    EXPECT_DOUBLE_EQ(model.timeStep(), 0.025);
}

TEST(DifferentialModelTests, ZeroCoefficientKeepsOutputConstant) {
    DifferentialModel model(0.0, 0.1);
    model.reset();
    EXPECT_DOUBLE_EQ(model.nextStep(1.0, 0.1), 1.0);
}


TEST(DifferentialModelTests, ReadsParametersAndRejectsTooSmallTimeStep) {
    DifferentialModel model;
    std::istringstream input("0.25\n0.00001\n0.02\n");
    std::ostringstream output;
    model.readParameters(input, output);
    EXPECT_DOUBLE_EQ(model.a(), 0.25);
    EXPECT_DOUBLE_EQ(model.timeStep(), 0.02);
    EXPECT_NE(output.str().find("Ошибка"), std::string::npos);
}

TEST(DifferentialModelTests, ZeroTimeDerivativeIsUnaffectedByInput) {
    DifferentialModel model(0.0, 0.5);
    model.reset();
    EXPECT_DOUBLE_EQ(model.nextStep(-1000.0, 0.5), 1.0);
    EXPECT_DOUBLE_EQ(model.nextStep(1000.0, 0.5), 1.0);
}
