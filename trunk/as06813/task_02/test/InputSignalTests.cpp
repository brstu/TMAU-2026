#include <gtest/gtest.h>
#include <cmath>
#include "InputSignal.h"

TEST(InputSignalTests, StepSignalAlwaysReturnsOne) {
    StepSignal signal;
    EXPECT_DOUBLE_EQ(signal.valueAt(0), 1.0);
    EXPECT_DOUBLE_EQ(signal.valueAt(100), 1.0);
}

TEST(InputSignalTests, ImpulseSignalIsOneOnlyAtInitialStep) {
    ImpulseSignal signal;
    EXPECT_DOUBLE_EQ(signal.valueAt(0), 1.0);
    EXPECT_DOUBLE_EQ(signal.valueAt(1), 0.0);
    EXPECT_DOUBLE_EQ(signal.valueAt(100), 0.0);
}

TEST(InputSignalTests, HarmonicSignalMatchesSine) {
    HarmonicSignal signal;
    EXPECT_DOUBLE_EQ(signal.valueAt(0), 0.0);
    EXPECT_NEAR(signal.valueAt(1), std::sin(1.0), 1e-12);
}
