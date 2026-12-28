#include <gtest/gtest.h>

#include <cmath>

#include "SignalGenerator.h"

TEST(SignalGenerator, StepIsAlwaysOne) {
    for (std::size_t tau = 0; tau < 10; ++tau) {
        EXPECT_DOUBLE_EQ(SignalGenerator::value(SignalType::Step, tau), 1.0);
    }
}

TEST(SignalGenerator, ImpulseOnlyAtZero) {
    EXPECT_DOUBLE_EQ(SignalGenerator::value(SignalType::Impulse, 0), 1.0);
    for (std::size_t tau = 1; tau < 10; ++tau) {
        EXPECT_DOUBLE_EQ(SignalGenerator::value(SignalType::Impulse, tau), 0.0);
    }
}

TEST(SignalGenerator, HarmonicEqualsSine) {
    for (std::size_t tau = 0; tau < 20; ++tau) {
        EXPECT_NEAR(SignalGenerator::value(SignalType::Harmonic, tau),
                    std::sin(static_cast<double>(tau)), 1e-12);
    }
}

TEST(SignalGenerator, TitlesAreHumanReadable) {
    EXPECT_EQ(SignalGenerator::title(SignalType::Step), "Ступенчатый");
    EXPECT_EQ(SignalGenerator::title(SignalType::Impulse), "Импульсный");
    EXPECT_EQ(SignalGenerator::title(SignalType::Harmonic), "Гармонический");
}
