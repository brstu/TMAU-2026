#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <cmath>
#include <memory>
#include <string>

#include "models.hpp"
#include "pid.hpp"
#include "simulator.hpp"

using ::testing::DoubleNear;
using ::testing::InSequence;
using ::testing::Return;

namespace {

class MockModel : public Model {
public:
    MOCK_METHOD(double, step, (double u), (override));
    MOCK_METHOD(double, output, (), (const, override));
    MOCK_METHOD(std::string, name, (), (const, override));
    MOCK_METHOD(double, sampleTime, (), (const, override));
};

std::unique_ptr<Model> makeModel(int choice) {
    if (choice == 1) {
        return std::make_unique<LinearModel16>(0.5, 0.2, 0.1, 1.0);
    }
    if (choice == 2) {
        return std::make_unique<NonlinearModel210>(0.8, 0.5);
    }
    return std::make_unique<DiffModel34>(0.5, 0.1, 1.0);
}

}  // namespace


TEST(Simulation, FixedStepsGiveNPlusInitialRow) {
    LinearModel16 model(0.5, 0.2, 0.1, 1.0);
    PidController pid(defaultGains(1), 1.0, 0.0, 250.0);

    const SimResult result = simulate(model, pid, 10.0, {Mode::FixedSteps, 25, 0.01});

    ASSERT_EQ(result.samples.size(), 26U);
    EXPECT_EQ(result.samples.front().tau, 0);
    EXPECT_DOUBLE_EQ(result.samples.front().u, 0.0);
    EXPECT_DOUBLE_EQ(result.samples.front().e, 10.0);
    EXPECT_EQ(result.samples.back().tau, 25);
}

TEST(Simulation, RowsAreConsistent) {
    DiffModel34 model(0.5, 0.1, 1.0);
    PidController pid(defaultGains(3), model.sampleTime(), 0.0, 250.0);

    const SimResult result = simulate(model, pid, 10.0, {Mode::FixedSteps, 10, 0.01});

    for (const Sample& s : result.samples) {
        EXPECT_NEAR(s.t, s.tau * 0.1, 1e-12);
        EXPECT_DOUBLE_EQ(s.g, 10.0);
        EXPECT_NEAR(s.e, s.g - s.y, 1e-12);
    }
}

TEST(Simulation, MockModelReceivesControlFromPid) {
    MockModel model;
    EXPECT_CALL(model, sampleTime()).WillRepeatedly(Return(1.0));
    {
        InSequence order;
        EXPECT_CALL(model, output()).WillOnce(Return(0.0));    // initial row
        EXPECT_CALL(model, output()).WillOnce(Return(0.0));    // error for step 1: e = 4
        EXPECT_CALL(model, step(DoubleNear(8.0, 1e-12))).WillOnce(Return(1.0));   // Kp = 2
        EXPECT_CALL(model, output()).WillOnce(Return(1.0));    // error for step 2: e = 3
        EXPECT_CALL(model, step(DoubleNear(6.0, 1e-12))).WillOnce(Return(2.0));
    }
    PidController pid({2.0, 0.0, 0.0}, 1.0, -100.0, 100.0);

    const SimResult result = simulate(model, pid, 4.0, {Mode::FixedSteps, 2, 0.01});

    ASSERT_EQ(result.samples.size(), 3U);
    EXPECT_DOUBLE_EQ(result.samples[1].u, 8.0);
    EXPECT_DOUBLE_EQ(result.samples[2].e, 2.0);
}

TEST(Simulation, ToleranceModeStopsWhenErrorIsSmall) {
    LinearModel16 model(0.5, 0.2, 0.1, 1.0);
    PidController pid(defaultGains(1), 1.0, 0.0, 250.0);

    const SimResult result = simulate(model, pid, 10.0, {Mode::Tolerance, 0, 0.05});

    EXPECT_TRUE(result.converged);
    EXPECT_LE(std::abs(result.samples.back().e), 0.05);
    for (std::size_t i = 0; i + 1 < result.samples.size(); ++i) {
        EXPECT_GT(std::abs(result.samples[i].e), 0.05);
    }
}

TEST(Simulation, ToleranceModeStopsImmediatelyIfAlreadyInside) {
    DiffModel34 model(0.5, 0.1, 1.0);
    PidController pid(defaultGains(3), 0.1, 0.0, 250.0);

    const SimResult result = simulate(model, pid, 1.0, {Mode::Tolerance, 0, 0.01});

    EXPECT_TRUE(result.converged);
    EXPECT_EQ(result.samples.size(), 1U);
}

TEST(Simulation, ToleranceModeReportsFailureIfUnreachable) {
    // u is limited to 1, the plant needs about 2.6 for y = 10: the error never drops
    NonlinearModel210 model(0.8, 0.5);
    PidController pid(defaultGains(2), 1.0, 0.0, 1.0);

    const SimResult result = simulate(model, pid, 10.0, {Mode::Tolerance, 0, 0.01});

    EXPECT_FALSE(result.converged);
    EXPECT_EQ(result.samples.size(), static_cast<std::size_t>(MAX_STEPS) + 1);
}

TEST(Simulation, ActuatorLimitIsRespected) {
    DiffModel34 model(0.5, 0.1, 1.0);
    PidController pid(defaultGains(3), 0.1, 0.0, 100.0);

    const SimResult result = simulate(model, pid, 20.0, {Mode::FixedSteps, 300, 0.01});

    for (const Sample& s : result.samples) {
        EXPECT_GE(s.u, 0.0);
        EXPECT_LE(s.u, 100.0);
    }
    EXPECT_NEAR(result.samples.back().y, std::sqrt(200.0), 0.05);   // u = 100 = a*y^2 at rest
}


// default gains must bring every plant to several setpoints without steady-state error
struct PlantCase {
    int model;
    double setpoint;
};

class PidConvergence : public ::testing::TestWithParam<PlantCase> {};

TEST_P(PidConvergence, DefaultGainsReachSetpoint) {
    const auto [choice, g] = GetParam();
    const auto model = makeModel(choice);
    PidController pid(defaultGains(choice), model->sampleTime(), 0.0, 250.0);

    const SimResult result = simulate(*model, pid, g, {Mode::Tolerance, 0, 0.05});

    EXPECT_TRUE(result.converged);
}

INSTANTIATE_TEST_SUITE_P(Plants, PidConvergence,
                         ::testing::Values(PlantCase{1, 5.0}, PlantCase{1, 10.0}, PlantCase{1, 20.0},
                                           PlantCase{2, 5.0}, PlantCase{2, 10.0}, PlantCase{2, 20.0},
                                           PlantCase{3, 5.0}, PlantCase{3, 10.0}, PlantCase{3, 20.0}),
                         [](const auto& info) {
                             return "Model" + std::to_string(info.param.model) + "_g" +
                                    std::to_string(static_cast<int>(info.param.setpoint));
                         });
