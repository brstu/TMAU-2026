#include "simulation.hpp"
#include "stability.hpp"
#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <sstream>
#include <vector>

namespace {
using namespace lab;

std::vector<Sample> trace(const Model& model, int n, double y0, const Signal& input) {
    std::vector<Sample> samples;
    std::ostringstream messages;
    EXPECT_TRUE(simulate(model, n, y0, input,
                         [&](Sample s) { samples.push_back(s); }, messages));
    return samples;
}

struct Trial {
    Model model;
    double initial;
    std::vector<double> input, expected;
};

class Response : public testing::TestWithParam<Trial> {};

TEST_P(Response, ReplaysRecordedInput) {
    const auto& t = GetParam();
    const auto result = trace(t.model, static_cast<int>(t.input.size()) - 1, t.initial,
                              [&](int k) { return t.input.at(k); });
    ASSERT_EQ(result.size(), t.expected.size());
    for (std::size_t k = 0; k < result.size(); ++k) {
        EXPECT_NEAR(result[k].output, t.expected[k], 1e-12) << "k=" << k;
        EXPECT_EQ(result[k].input, t.input[k]);
    }
}

INSTANTIATE_TEST_SUITE_P(Manual, Response, testing::Values(
    Trial{Linear{0.5, 2, 3}, 0, {1, 0, 0, 0, 0}, {0, 2, 1, 3.5, 1.75}},
    Trial{Linear{0, 0, 1}, 4, {2, -3, 5, 7, 0, 0}, {4, 0, 0, 2, -3, 5}},
    Trial{Linear{-0.5, 1, -1}, 2, {2, 2, 2, 2}, {2, 1, 1.5, -0.75}},
    Trial{Logarithmic{0, 2}, 1, {1, -1, 0, 0}, {1, 1.3862943611198906, 1.3862943611198906, 0}},
    Trial{Logarithmic{0.5, 1}, 3.141592653589793, {0, 0, 0}, {3.141592653589793, -1.5707963267948966, 0}},
    Trial{Decay{1, 0.5, 2, 0.25}, 2, {1, 0, 0}, {2, 1.5, 0.84375}},
    Trial{Decay{0, 0, 1, 0.5}, -1, {2, 3, 0}, {-1, 0, 1.5}}
));

class Rest : public testing::TestWithParam<Model> {};
TEST_P(Rest, ZeroIsAnEquilibrium) {
    const auto result = trace(GetParam(), 50, 0, makeSignal(Mode::step, 0));
    ASSERT_EQ(result.size(), 51u);
    for (const Sample& s : result) {
        EXPECT_DOUBLE_EQ(s.output, 0);
    }
}
INSTANTIATE_TEST_SUITE_P(AllModels, Rest, testing::Values(
    Model{Linear{0.7, 1, 2}}, Model{Logarithmic{0.5, 2}}, Model{Decay{1, 0.2, 3, 0.1}}));

struct PoleCase {
    double root;
    bool stable;
    const char* message;
};

class Pole : public testing::TestWithParam<PoleCase> {};
TEST_P(Pole, PredictsFreeMotionBeforeReadingSignal) {
    const auto p = GetParam();
    const Linear model{p.root, 40, -60};
    const auto prediction = analyze(model);
    EXPECT_EQ(prediction.root, p.root);
    EXPECT_EQ(prediction.stable(), p.stable);
    std::ostringstream log;
    double last = 0;
    const auto zero = [&](int k) {
        if (k == 0) {
            EXPECT_NE(log.str().find(p.message), std::string::npos);
            EXPECT_EQ(log.str().find("Предупреждение") == std::string::npos, p.stable);
        }
        return 0.0;
    };
    ASSERT_TRUE(simulate(model, 5, 1, zero, [&](Sample s) { last = s.output; }, log));
    EXPECT_NEAR(last, std::pow(p.root, 5), 1e-13);
}

INSTANTIATE_TEST_SUITE_P(UnitCircle, Pole, testing::Values(
    PoleCase{0, true, "затухает"},
    PoleCase{std::nextafter(1., 0.), true, "затухает"},
    PoleCase{std::nextafter(-1., 0.), true, "затухает"},
    PoleCase{1, false, "граница"},
    PoleCase{-1, false, "граница"},
    PoleCase{std::nextafter(1., 2.), false, "неустойчива"},
    PoleCase{std::nextafter(-1., -2.), false, "неустойчива"},
    PoleCase{1.25, false, "неустойчива"},
    PoleCase{-1.5, false, "неустойчива"}
));

class Settling : public testing::TestWithParam<double> {};
TEST_P(Settling, ConstantInputApproachesFixedPoint) {
    const double a = GetParam();
    const Linear model{a, 0.5, 0.2};
    const auto result = trace(model, 200, -2, makeSignal(Mode::step, 3));
    ASSERT_EQ(result.size(), 201u);
    EXPECT_NEAR(result.back().output, 2.1 / (1 - a), 1e-10);
}
INSTANTIATE_TEST_SUITE_P(StablePoles, Settling, testing::Values(-0.8, 0., 0.5, 0.85));

class Euler : public testing::TestWithParam<int> {};
TEST_P(Euler, HalvingStepReducesErrorAtSameTime) {
    // y' = -y - y^2, y(0)=1, y(1)=1/(2e-1).
    const auto error = [](int n) {
        const auto rows = trace(Decay{1, 1, 0, 1.0 / n}, n, 1, makeSignal(Mode::step, 0));
        EXPECT_DOUBLE_EQ(rows.at(n).time, 1);
        return std::abs(rows.at(n).output - 1 / (2 * std::exp(1.) - 1));
    };
    const double coarse = error(GetParam());
    const double fine = error(2 * GetParam());
    EXPECT_GT(fine, 0.4 * coarse);
    EXPECT_LT(fine, 0.55 * coarse);
    EXPECT_LT(coarse, 0.4 / GetParam());
}
INSTANTIATE_TEST_SUITE_P(Mesh, Euler, testing::Values(10, 25, 100));

struct InputCase {
    Mode mode;
    std::vector<double> values;
};
class Excitation : public testing::TestWithParam<InputCase> {};
TEST_P(Excitation, DirectChannelReproducesInputOneStepLater) {
    const auto& p = GetParam();
    const auto rows = trace(Linear{0, 1, 0}, 4, 0, makeSignal(p.mode, -2));
    ASSERT_EQ(rows.size(), 5u);
    for (int k = 0; k < 4; ++k) {
        EXPECT_NEAR(rows.at(k+1).output, p.values.at(k), 1e-13);
    }
}
INSTANTIATE_TEST_SUITE_P(Control, Excitation, testing::Values(
    InputCase{Mode::step, {-2, -2, -2, -2}},
    InputCase{Mode::impulse, {1, 0, 0, 0}},
    InputCase{Mode::harmonic, {0, 0.8414709848078965, 0.9092974268256817, 0.1411200080598672}}
));

TEST(LogInput, TinyMagnitudesSurviveRounding) {
    const Logarithmic model{0, 1};
    EXPECT_NEAR(model.next(0, -1e-18), 1e-18, 1e-32);
    EXPECT_EQ(model.next(0, -1e-18), model.next(0, 1e-18));
}

TEST(Signal, UnknownModeIsRejected) {
    EXPECT_THROW(makeSignal(static_cast<Mode>(0), 0), std::invalid_argument);
}

TEST(Safety, OverflowDoesNotReachRecording) {
    std::ostringstream messages;
    int count = 0;
    EXPECT_FALSE(simulate(Linear{2, 0, 0}, 3, std::numeric_limits<double>::max(),
                          makeSignal(Mode::step, 0), [&](Sample) { ++count; }, messages));
    EXPECT_EQ(count, 1);
    EXPECT_NE(messages.str().find("шаге 1"), std::string::npos);
}

}
