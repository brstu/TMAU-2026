#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "SignalGenerator.h"

TEST(SignalGeneratorTest, StepSignalWithAmplitude) {
    SignalGenerator gen(SignalType::Step, 2.5);
    EXPECT_EQ(gen.type(), SignalType::Step);
    EXPECT_DOUBLE_EQ(gen.amplitude(), 2.5);
    EXPECT_EQ(gen.csvName(), "Step");
    EXPECT_EQ(gen.displayName(), "Ступенчатое");

    for (int tau : {0, 1, 5, 100}) {
        EXPECT_DOUBLE_EQ(gen.sample(tau), 2.5);
    }
}

TEST(SignalGeneratorTest, ImpulseSignalAtTauZeroOnly) {
    SignalGenerator gen(SignalType::Impulse, 3.0);
    EXPECT_EQ(gen.csvName(), "Impulse");
    EXPECT_DOUBLE_EQ(gen.sample(0), 3.0);
    for (int tau : {1, 2, 10, 50}) {
        EXPECT_DOUBLE_EQ(gen.sample(tau), 0.0);
    }
}

TEST(SignalGeneratorTest, HarmonicSignalInRadians) {
    SignalGenerator gen(SignalType::Harmonic, 2.0);
    EXPECT_EQ(gen.csvName(), "Harmonic");
    EXPECT_DOUBLE_EQ(gen.sample(0), 0.0);
    EXPECT_NEAR(gen.sample(1), 2.0 * std::sin(1.0), 1e-12);
    EXPECT_NEAR(gen.sample(2), 2.0 * std::sin(2.0), 1e-12);
    EXPECT_NEAR(gen.sample(3), 2.0 * std::sin(3.0), 1e-12);
}

TEST(SignalGeneratorTest, RejectsInvalidAmplitudeOrNegativeTau) {
    EXPECT_THROW(
        SignalGenerator(SignalType::Step, std::numeric_limits<double>::quiet_NaN()),
        std::invalid_argument
    );

    SignalGenerator gen(SignalType::Step);
    EXPECT_THROW(gen.sample(-1), std::invalid_argument);
}
