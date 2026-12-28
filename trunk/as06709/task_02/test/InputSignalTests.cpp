#include <gtest/gtest.h>

#include "InputSignal.h"

#include <cmath>

TEST(InputSignalTest, StepSignalIsConstant) {
    EXPECT_DOUBLE_EQ(generateInput(InputSignal::Step, 0, 2.5), 2.5);
    EXPECT_DOUBLE_EQ(generateInput(InputSignal::Step, 10, -3.0), -3.0);
}

TEST(InputSignalTest, ImpulseSignalIsOneOnlyAtFirstStep) {
    EXPECT_DOUBLE_EQ(generateInput(InputSignal::Impulse, 0), 1.0);
    EXPECT_DOUBLE_EQ(generateInput(InputSignal::Impulse, 1), 0.0);
    EXPECT_DOUBLE_EQ(generateInput(InputSignal::Impulse, 10), 0.0);
}

TEST(InputSignalTest, HarmonicSignalMatchesSine) {
    EXPECT_DOUBLE_EQ(generateInput(InputSignal::Harmonic, 0), 0.0);
    EXPECT_NEAR(generateInput(InputSignal::Harmonic, 1), std::sin(1.0), 1e-12);
    EXPECT_NEAR(generateInput(InputSignal::Harmonic, 2), std::sin(2.0), 1e-12);
}
