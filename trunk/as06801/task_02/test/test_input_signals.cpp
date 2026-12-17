// Тесты режимов управления (ступенчатый, импульсный, гармонический) с подменой модели (Google Mock).
#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <vector>
#include "simulator.hpp"
#include "test_utils.hpp"

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::Invoke;
using ::testing::Return;

namespace {

constexpr int kSteps = 6;
constexpr double kAmp = 2.5;

double expectedStep(int) { return kAmp; }
double expectedImpulse(int tau) { return tau == 0 ? 1.0 : 0.0; }
double expectedSine(int tau) { return std::sin(static_cast<double>(tau)); }

struct ControlCase {
    Input type;
    const char* name;
    double (*expected)(int);
};

class ControlMode : public ::testing::TestWithParam<ControlCase> {};

// Заглушка модели записывает контекст каждого шага: симулятор должен передавать ей
// последовательные моменты tau = 0..n-1 и значение входа, соответствующее режиму управления.
TEST_P(ControlMode, ModelReceivesExpectedControl) {
    const auto [type, name, expected] = GetParam();
    MockModel model;
    std::vector<int> moments;
    std::vector<double> controls;
    EXPECT_CALL(model, nextStep(_)).Times(kSteps).WillRepeatedly(Invoke([&](const Ctx& c) {
        moments.push_back(c.t);
        controls.push_back(c.U());
        return 0.0;
    }));

    simulate(model, makeInput(type, kSteps, kAmp), 0.0, kSteps);

    ASSERT_EQ(moments.size(), static_cast<size_t>(kSteps)) << name;
    for (int tau = 0; tau < kSteps; ++tau) {
        EXPECT_EQ(moments[tau], tau) << name;
        EXPECT_NEAR(controls[tau], expected(tau), 1e-12) << name << ", tau = " << tau;
    }
}

INSTANTIATE_TEST_SUITE_P(Modes, ControlMode, ::testing::Values(
    ControlCase{Input::Step, "step", expectedStep},
    ControlCase{Input::Impulse, "impulse", expectedImpulse},
    ControlCase{Input::Sine, "sine", expectedSine}));

class InputGeneration : public ::testing::TestWithParam<ControlCase> {};

TEST_P(InputGeneration, MakeInputProducesNPlusOneSamples) {
    const auto [type, name, expected] = GetParam();
    const auto u = makeInput(type, kSteps, kAmp);
    ASSERT_EQ(u.size(), static_cast<size_t>(kSteps) + 1) << name;
    for (int tau = 0; tau <= kSteps; ++tau) {
        EXPECT_NEAR(u[tau], expected(tau), 1e-12) << name << ", tau = " << tau;
        EXPECT_DOUBLE_EQ(u[tau], inputValue(type, tau, kAmp)) << name;
    }
    EXPECT_STREQ(inputName(type), name);
}

INSTANTIATE_TEST_SUITE_P(Modes, InputGeneration, ::testing::Values(
    ControlCase{Input::Step, "step", expectedStep},
    ControlCase{Input::Impulse, "impulse", expectedImpulse},
    ControlCase{Input::Sine, "sine", expectedSine}));

// ------------------------------------------------ поведение simulate() на заглушке

TEST(Simulate, StoresModelOutputsAndPassesHistory) {
    MockModel model;
    std::vector<double> seenY;
    EXPECT_CALL(model, nextStep(_)).Times(3).WillRepeatedly(Invoke([&](const Ctx& c) {
        seenY.push_back(c.Y());
        return c.Y() + 1.0;
    }));

    const auto y = simulate(model, makeInput(Input::Step, 3, 1.0), 10.0, 3);

    EXPECT_EQ(y, (std::vector<double>{10.0, 11.0, 12.0, 13.0}));
    EXPECT_EQ(seenY, (std::vector<double>{10.0, 11.0, 12.0}));
}

TEST(Simulate, StopsWhenModelDiverges) {
    MockModel model;
    EXPECT_CALL(model, nextStep(_))
        .WillOnce(Return(1.0))
        .WillOnce(Return(2.0))
        .WillOnce(Return(std::numeric_limits<double>::infinity()));

    CoutCapture capture;
    const auto y = simulate(model, makeInput(Input::Step, 10, 1.0), 0.0, 10);

    EXPECT_EQ(y, (std::vector<double>{0.0, 1.0, 2.0}));
    EXPECT_THAT(capture.str(), HasSubstr("Расходимость"));
}

}  // namespace
