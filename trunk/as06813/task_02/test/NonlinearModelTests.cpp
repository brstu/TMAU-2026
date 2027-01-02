#include <gtest/gtest.h>
#include <sstream>
#include "NonlinearModel.h"

TEST(NonlinearModelTests, PositiveInputSwitchesRelayToPositive) {
    NonlinearModel model;
    EXPECT_NEAR(model.nextStep(1.0, 1.0), 0.5, 1e-12);
}

TEST(NonlinearModelTests, NegativeInputSwitchesRelayToNegative) {
    NonlinearModel model;
    EXPECT_NEAR(model.nextStep(-1.0, 1.0), -0.5, 1e-12);
}

TEST(NonlinearModelTests, HysteresisRetainsPositiveStateInsideDeadBand) {
    NonlinearModel model;
    model.nextStep(1.0, 1.0);
    EXPECT_NEAR(model.nextStep(0.0, 1.0), 0.85, 1e-12);
}

TEST(NonlinearModelTests, ZeroOutputAndZeroInputSelectNegativeRelayState) {
    NonlinearModel model;
    EXPECT_NEAR(model.nextStep(0.0, 1.0), -0.5, 1e-12);
}

TEST(NonlinearModelTests, ChecksHysteresisBoundaryAtPositiveEpsilon) {
    NonlinearModel model(0.7, 0.5, 0.2);
    // This assertion follows the relay inequalities implemented in Lab 1.
    EXPECT_NEAR(model.nextStep(0.2, 1.0), -0.5, 1e-12);
}

TEST(NonlinearModelTests, ChecksHysteresisBoundaryAtNegativeEpsilonAfterPositiveState) {
    NonlinearModel model(0.7, 0.5, 0.2);
    model.nextStep(1.0, 1.0);
    EXPECT_NEAR(model.nextStep(-0.2, 1.0), 0.85, 1e-12);
}


TEST(NonlinearModelTests, ReadsParametersAndRetriesInvalidHysteresisWidth) {
    NonlinearModel model;
    std::istringstream input("0.6\n0.4\n-0.1\n0.25\n");
    std::ostringstream output;
    model.readParameters(input, output);
    EXPECT_DOUBLE_EQ(model.a(), 0.6);
    EXPECT_DOUBLE_EQ(model.b(), 0.4);
    EXPECT_DOUBLE_EQ(model.epsilon(), 0.25);
    EXPECT_NE(output.str().find("Ошибка"), std::string::npos);
}

TEST(NonlinearModelTests, NegativeInputBelowLowerThresholdSelectsNegativeRelay) {
    NonlinearModel model(0.0, 2.0, 0.2);
    EXPECT_DOUBLE_EQ(model.nextStep(-0.200001, 1.0), -2.0);
}

TEST(NonlinearModelTests, PositiveInputAboveUpperThresholdSelectsPositiveRelay) {
    NonlinearModel model(0.0, 2.0, 0.2);
    EXPECT_DOUBLE_EQ(model.nextStep(0.200001, 1.0), 2.0);
}
