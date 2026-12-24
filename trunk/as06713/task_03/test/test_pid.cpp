#include "control.hpp"
#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <sstream>
using namespace thermal;

TEST(ControllerLaw, IncrementUsesTwoPreviousErrors) {
    Controller pid({2, 0.5, 0.25}, 0.5);
    EXPECT_DOUBLE_EQ(pid.update(2), 5.5);
    EXPECT_DOUBLE_EQ(pid.update(2), 5);
    EXPECT_DOUBLE_EQ(pid.update(1), 2.75);
}
TEST(ControllerLaw, SaturationDoesNotAccumulateHiddenExcess) {
    Controller pid({0, 1, 0}, 1);
    EXPECT_DOUBLE_EQ(pid.update(15), 12);
    EXPECT_DOUBLE_EQ(pid.update(15), 12);
    EXPECT_DOUBLE_EQ(pid.update(-3), 9);
    EXPECT_DOUBLE_EQ(pid.update(-15), 0);
    EXPECT_DOUBLE_EQ(pid.update(1), 1);
}
TEST(ControllerLaw, RejectsInvalidParameters) {
    EXPECT_THROW(Controller({}, 0), std::invalid_argument);
    EXPECT_THROW(Controller((Gains{0, std::numeric_limits<double>::infinity(), 0}), 1),
                 std::invalid_argument);
}
TEST(PlantStep, DelayedInputArrivesAfterTwoIntervals) {
    Plant p(Object::delayed);
    EXPECT_DOUBLE_EQ(p.advance(2), 1);
    EXPECT_DOUBLE_EQ(p.advance(0), 0.8);
    EXPECT_NEAR(p.advance(0), 1.04, 1e-14);
}
TEST(PlantStep, LogarithmIsEvenInTheInput) {
    Plant a(Object::logarithmic), b(Object::logarithmic);
    EXPECT_NEAR(a.advance(-1), 0.5545177444479562, 1e-14);
    EXPECT_NEAR(b.advance(1), 0.5545177444479562, 1e-14);
}
TEST(PlantStep, EulerStepIncludesQuadraticLoss) {
    Plant p(Object::decay, 2);
    EXPECT_NEAR(p.advance(3), 2.18, 1e-14);
}
class Loop : public testing::TestWithParam<Object> {
protected:
    Experiment setup(Mode mode, double target) const {
        return {GetParam(), mode, preset(GetParam()), target, 0.02, 200};
    }
};
TEST_P(Loop, FixedHorizonAndSteadyStateAtTwoTargets) {
    for (double target : {20.5, 21.0}) {
        const auto result = run(setup(Mode::fixed, target));
        ASSERT_EQ(result.samples.size(), 201u);
        EXPECT_EQ(result.stop, Stop::completed);
        EXPECT_DOUBLE_EQ(result.samples.back().time, 200 * interval(GetParam()));
        for (std::size_t k = 190; k < result.samples.size(); ++k)
            EXPECT_NEAR(result.samples[k].temperature, target, 0.02);
    }
}
TEST_P(Loop, ToleranceReturnsFirstMatchingSample) {
    auto s = setup(Mode::tolerance, 21);
    const auto result = run(s);
    ASSERT_EQ(result.stop, Stop::reached);
    ASSERT_GE(result.samples.size(), 2u);
    EXPECT_LE(std::abs(result.samples.back().error), s.epsilon);
    for (auto it = result.samples.begin(); it != result.samples.end()-1; ++it)
        EXPECT_GT(std::abs(it->error), s.epsilon);
}
TEST_P(Loop, ZeroInitialErrorStopsImmediately) {
    const auto result = run(setup(Mode::tolerance, 20));
    EXPECT_EQ(result.stop, Stop::reached);
    EXPECT_EQ(result.samples.size(), 1u);
}
TEST_P(Loop, UnreachableCoolingRequestStopsAtLimit) {
    auto s = setup(Mode::tolerance, 19);
    s.maxSteps = 8;
    const auto result = run(s);
    EXPECT_EQ(result.stop, Stop::limit);
    EXPECT_EQ(result.samples.size(), 9u);
    EXPECT_DOUBLE_EQ(result.samples.back().input, 0);
}
INSTANTIATE_TEST_SUITE_P(Variant20, Loop, testing::Values(Object::delayed,Object::logarithmic,Object::decay));
TEST(ExperimentInput, InvalidToleranceOrHorizon) {
    Experiment s{Object::decay, Mode::fixed, {}, 21, 0, 20};
    EXPECT_THROW(run(s), std::invalid_argument);
    s.epsilon = 0.1;
    s.maxSteps = -1;
    EXPECT_THROW(run(s), std::invalid_argument);
}
TEST(Export, InitialSampleHasNoAppliedCommand) {
    Experiment s{Object::delayed, Mode::fixed, {}, 21, 0.1, 0};
    std::ostringstream stream;
    writeCsv(stream,s,run(s));
    EXPECT_EQ(stream.str(),"k,time,target,temperature,error,input\n0,0,21,20,1,0\n");
}
