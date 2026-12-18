#include "InputSignal.h"

#include <gtest/gtest.h>

#include <cmath>

TEST(SignalTests, StepSignalIsAlwaysOne) {
    const StepSignal signal;

    EXPECT_DOUBLE_EQ(signal.valueAt(0), 1.0);
    EXPECT_DOUBLE_EQ(signal.valueAt(1), 1.0);
    EXPECT_DOUBLE_EQ(signal.valueAt(100), 1.0);
}

TEST(SignalTests, ImpulseSignalIsOneOnlyAtZero) {
    const ImpulseSignal signal;

    EXPECT_DOUBLE_EQ(signal.valueAt(0), 1.0);
    EXPECT_DOUBLE_EQ(signal.valueAt(1), 0.0);
    EXPECT_DOUBLE_EQ(signal.valueAt(50), 0.0);
}

TEST(SignalTests, HarmonicSignalUsesSine) {
    const HarmonicSignal signal;

    for (int tau = 0; tau < 10; ++tau) {
        EXPECT_DOUBLE_EQ(signal.valueAt(tau), std::sin(static_cast<double>(tau)));
    }
}

TEST(SignalTests, SignalsHaveNames) {
    const StepSignal step;
    const ImpulseSignal impulse;
    const HarmonicSignal harmonic;

    EXPECT_FALSE(step.name().empty());
    EXPECT_FALSE(impulse.name().empty());
    EXPECT_FALSE(harmonic.name().empty());
}
