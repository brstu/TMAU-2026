// Тесты режимов управления (ступенчатый, импульсный, гармонический) с подменой модели (Google Mock).
#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

#include "InputSignal.h"
#include "Simulation.h"
#include "test_utils.hpp"

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::Invoke;
using ::testing::Return;

namespace {

constexpr int kSteps = 6;
constexpr double kAmplitude = 2.5;

double expectedStep(int) { return kAmplitude; }
double expectedImpulse(int tau) { return tau == 0 ? 1.0 : 0.0; }
double expectedHarmonic(int tau) { return std::sin(static_cast<double>(tau)); }

struct ControlCase {
    InputKind kind;
    const char* tag;
    double (*expected)(int tau);
};

const ControlCase kControlCases[] = {
    {InputKind::Step, "step", expectedStep},
    {InputKind::Impulse, "impulse", expectedImpulse},
    {InputKind::Harmonic, "harmonic", expectedHarmonic},
};

class ControlMode : public ::testing::TestWithParam<ControlCase> {};

// Заглушка модели записывает аргументы каждого шага: симулятор должен вызывать её kSteps раз
// и подавать на вход значение, соответствующее режиму управления.
TEST_P(ControlMode, ModelReceivesExpectedControl) {
    const auto [kind, tag, expected] = GetParam();
    MockModel model;
    std::vector<double> controls;
    EXPECT_CALL(model, nextStep(_, _)).Times(kSteps).WillRepeatedly(Invoke([&](double, double u) {
        controls.push_back(u);
        return 0.0;
    }));

    simulate(model, kind, kSteps, 0.0, kAmplitude);

    ASSERT_EQ(controls.size(), static_cast<std::size_t>(kSteps)) << tag;
    for (int tau = 0; tau < kSteps; ++tau) {
        EXPECT_NEAR(controls[static_cast<std::size_t>(tau)], expected(tau), 1e-12) << tag << ", tau = " << tau;
    }
}

INSTANTIATE_TEST_SUITE_P(Modes, ControlMode, ::testing::ValuesIn(kControlCases));

class InputGeneration : public ::testing::TestWithParam<ControlCase> {};

TEST_P(InputGeneration, BuildInputProducesStepsPlusOneSamples) {
    const auto [kind, tag, expected] = GetParam();
    const std::vector<double> input = buildInput(kind, kSteps, kAmplitude);
    ASSERT_EQ(input.size(), static_cast<std::size_t>(kSteps) + 1) << tag;
    for (int tau = 0; tau <= kSteps; ++tau) {
        EXPECT_NEAR(input[static_cast<std::size_t>(tau)], expected(tau), 1e-12) << tag << ", tau = " << tau;
        EXPECT_DOUBLE_EQ(input[static_cast<std::size_t>(tau)], inputValue(kind, tau, kAmplitude)) << tag;
    }
    EXPECT_EQ(inputTag(kind), tag);
    EXPECT_FALSE(inputLabel(kind).empty());
}

INSTANTIATE_TEST_SUITE_P(Modes, InputGeneration, ::testing::ValuesIn(kControlCases));

TEST(InputSignal, UnknownKindIsRejected) {
    const auto unknown = static_cast<InputKind>(99);
    EXPECT_THROW(inputValue(unknown, 0, 1.0), std::invalid_argument);
    EXPECT_THROW(inputLabel(unknown), std::invalid_argument);
    EXPECT_THROW(inputTag(unknown), std::invalid_argument);
}

TEST(InputSignal, NegativeStepCountIsRejected) {
    EXPECT_THROW(buildInput(InputKind::Step, -1, 1.0), std::invalid_argument);
}

// ------------------------------------------------ поведение simulate() на заглушке

TEST(Simulate, StoresModelOutputsAndPassesHistory) {
    MockModel model;
    std::vector<double> seenY;
    EXPECT_CALL(model, nextStep(_, _)).Times(3).WillRepeatedly(Invoke([&](double y, double) {
        seenY.push_back(y);
        return y + 1.0;
    }));

    const std::vector<Sample> samples = simulate(model, InputKind::Step, 3, 10.0, 1.0);

    expectOutputs(samples, {10.0, 11.0, 12.0, 13.0});
    EXPECT_EQ(seenY, (std::vector<double>{10.0, 11.0, 12.0}));
    EXPECT_EQ(samples.back().tau, 3);
}

TEST(Simulate, ZeroStepsReturnsOnlyInitialSample) {
    MockModel model;
    EXPECT_CALL(model, nextStep(_, _)).Times(0);
    const std::vector<Sample> samples = simulate(model, InputKind::Step, 0, 2.0, 1.0);
    ASSERT_EQ(samples.size(), 1u);
    EXPECT_EQ(samples[0].tau, 0);
    EXPECT_DOUBLE_EQ(samples[0].output, 2.0);
}

TEST(Simulate, NegativeStepCountIsRejected) {
    MockModel model;
    EXPECT_THROW(simulate(model, InputKind::Step, -3, 0.0, 1.0), std::invalid_argument);
}

TEST(Simulate, StopsWhenModelDiverges) {
    MockModel model;
    EXPECT_CALL(model, nextStep(_, _))
        .WillOnce(Return(1.0))
        .WillOnce(Return(2.0))
        .WillOnce(Return(std::numeric_limits<double>::infinity()));

    const std::vector<Sample> samples = simulate(model, InputKind::Step, 10, 0.0, 1.0);

    expectOutputs(samples, {0.0, 1.0, 2.0});
}

}  // namespace
