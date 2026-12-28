#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include "LinearModel18.h"
#include "Simulator.h"

TEST(Simulator, ReturnsRequestedNumberOfSamples) {
    const LinearModel18 model(0.5, 0.2, 1.0, 0.5);
    const Simulator simulator(model, SignalType::Step, 1.0);

    const std::vector<Sample> samples = simulator.run(5);

    ASSERT_EQ(samples.size(), 5U);
    for (std::size_t i = 0; i < samples.size(); ++i) {
        EXPECT_EQ(samples[i].tau, i);
    }
}

TEST(Simulator, StepResponseMatchesHandCalculation) {
    const LinearModel18 model(0.5, 0.2, 1.0, 0.5);
    const Simulator simulator(model, SignalType::Step, 1.0);

    const std::vector<Sample> samples = simulator.run(2);

    ASSERT_EQ(samples.size(), 2U);
    EXPECT_NEAR(samples[0].y, 1.7, 1e-12);
    EXPECT_NEAR(samples[1].y, 2.55, 1e-12);
}

TEST(Simulator, ImpulseResponseUsesPreviousInput) {
    const LinearModel18 model(0.5, 0.2, 1.0, 0.5);
    const Simulator simulator(model, SignalType::Impulse, 0.0);

    const std::vector<Sample> samples = simulator.run(2);

    ASSERT_EQ(samples.size(), 2U);
    EXPECT_DOUBLE_EQ(samples[0].u, 1.0);
    EXPECT_DOUBLE_EQ(samples[1].u, 0.0);
    EXPECT_NEAR(samples[0].y, 1.0, 1e-12);
    EXPECT_NEAR(samples[1].y, 1.0, 1e-12);
}

TEST(Simulator, ZeroStepsProduceEmptyTable) {
    const LinearModel18 model(0.5, 0.2, 1.0, 0.5);
    const Simulator simulator(model, SignalType::Harmonic, 0.0);

    EXPECT_TRUE(simulator.run(0).empty());
}

TEST(Simulator, HarmonicSignalIsAppliedToModel) {
    const LinearModel18 model(0.0, 0.0, 1.0, 0.0);
    const Simulator simulator(model, SignalType::Harmonic, 0.0);

    const std::vector<Sample> samples = simulator.run(3);

    ASSERT_EQ(samples.size(), 3U);
    for (const Sample& sample : samples) {
        EXPECT_NEAR(sample.y, sample.u, 1e-12);
    }
}
