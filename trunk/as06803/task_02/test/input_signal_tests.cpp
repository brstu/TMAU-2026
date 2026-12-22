#include "Model.h"

#include <gtest/gtest.h>

#include <cmath>

TEST(InputSignalTest, StepSignalReturnsAmplitudeAtEveryStep) {
    EXPECT_DOUBLE_EQ(getInputValue(InputSignal::Step, 0, 2.5), 2.5);
    EXPECT_DOUBLE_EQ(getInputValue(InputSignal::Step, 10, 2.5), 2.5);
}

TEST(InputSignalTest, ImpulseSignalIsOneOnlyAtInitialStep) {
    EXPECT_DOUBLE_EQ(getInputValue(InputSignal::Impulse, 0, 2.5), 1.0);
    EXPECT_DOUBLE_EQ(getInputValue(InputSignal::Impulse, 1, 2.5), 0.0);
    EXPECT_DOUBLE_EQ(getInputValue(InputSignal::Impulse, 10, 2.5), 0.0);
}

TEST(InputSignalTest, HarmonicSignalIsSineOfStepNumber) {
    EXPECT_DOUBLE_EQ(getInputValue(InputSignal::Harmonic, 0, 1.0), 0.0);
    EXPECT_NEAR(getInputValue(InputSignal::Harmonic, 1, 1.0), std::sin(1.0), 1e-12);
    EXPECT_NEAR(getInputValue(InputSignal::Harmonic, 2, 1.0), std::sin(2.0), 1e-12);
}

TEST(InputSignalTest, ReturnsNamesForAllSignals) {
    EXPECT_NE(getInputSignalName(InputSignal::Step).find("Ступенчатое"), std::string::npos);
    EXPECT_NE(getInputSignalName(InputSignal::Impulse).find("Импульсное"), std::string::npos);
    EXPECT_NE(getInputSignalName(InputSignal::Harmonic).find("Гармоническое"), std::string::npos);
}
