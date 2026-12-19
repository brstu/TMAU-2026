#include "input_signal.h"

#include <gtest/gtest.h>

#include <cmath>

TEST(StepSignalTest, ConstantValue) {
    const StepSignal s(5.5);
    EXPECT_DOUBLE_EQ(s.value(0), 5.5);
    EXPECT_DOUBLE_EQ(s.value(1), 5.5);
    EXPECT_DOUBLE_EQ(s.value(100), 5.5);
    EXPECT_EQ(s.title(), "Ступенчатое");
}

TEST(StepSignalTest, NegativeValue) {
    const StepSignal s(-3.14);
    EXPECT_DOUBLE_EQ(s.value(42), -3.14);
}

TEST(ImpulseSignalTest, OnlyFirstStepIsOne) {
    const ImpulseSignal s;
    EXPECT_DOUBLE_EQ(s.value(0), 1.0);
    EXPECT_DOUBLE_EQ(s.value(1), 0.0);
    EXPECT_DOUBLE_EQ(s.value(100), 0.0);
    EXPECT_EQ(s.title(), "Импульсное");
}

TEST(HarmonicSignalTest, SineValues) {
    const HarmonicSignal s;
    for (int i = 0; i < 10; ++i)
        EXPECT_NEAR(s.value(i), std::sin(static_cast<double>(i)), 1e-15);
    EXPECT_EQ(s.title(), "Гармоническое");
}