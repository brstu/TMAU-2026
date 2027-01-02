#include <gtest/gtest.h>
#include <sstream>
#include "LinearModel.h"

TEST(LinearModelTests, CalculatesDefaultStepResponse) {
    LinearModel model;
    EXPECT_NEAR(model.nextStep(1.0, 1.0), 0.5, 1e-12);
    EXPECT_NEAR(model.nextStep(1.0, 1.0), 0.9, 1e-12);
    EXPECT_NEAR(model.nextStep(1.0, 1.0), 1.12, 1e-12);
}

TEST(LinearModelTests, ResetClearsBothCurrentAndPreviousOutput) {
    LinearModel model;
    model.nextStep(1.0, 1.0);
    model.nextStep(1.0, 1.0);
    model.reset();
    EXPECT_DOUBLE_EQ(model.getOutput(), 0.0);
    EXPECT_NEAR(model.nextStep(0.0, 1.0), 0.0, 1e-12);
}

TEST(LinearModelTests, SupportsZeroInputAndZeroCoefficients) {
    LinearModel model(0.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(model.nextStep(0.0, 1.0), 0.0);
    EXPECT_DOUBLE_EQ(model.nextStep(100.0, 1.0), 0.0);
}

TEST(LinearModelTests, ExposesModelIdentity) {
    LinearModel model;
    EXPECT_EQ(model.code(), "1.3");
    EXPECT_FALSE(model.name().empty());
}


TEST(LinearModelTests, ReadsCustomParametersFromProvidedStreams) {
    LinearModel model;
    std::istringstream input("0.1\n0.2\n0.3\n");
    std::ostringstream output;
    model.readParameters(input, output);
    EXPECT_DOUBLE_EQ(model.a1(), 0.1);
    EXPECT_DOUBLE_EQ(model.a2(), 0.2);
    EXPECT_DOUBLE_EQ(model.b(), 0.3);
    EXPECT_DOUBLE_EQ(model.nextStep(1.0, 1.0), 0.3);
}

TEST(LinearModelTests, UsesDefaultParametersForEmptyLines) {
    LinearModel model(0.1, 0.2, 0.3);
    std::istringstream input("\n\n\n");
    std::ostringstream output;
    model.readParameters(input, output);
    EXPECT_DOUBLE_EQ(model.a1(), 0.1);
    EXPECT_DOUBLE_EQ(model.a2(), 0.2);
    EXPECT_DOUBLE_EQ(model.b(), 0.3);
}
