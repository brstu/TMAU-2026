#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "LinearModel.h"
#include "DifferentialModel.h"
#include "Simulation.h"

class MockInputSignal : public InputSignal {
public:
    MOCK_METHOD(double, valueAt, (std::size_t k), (const, override));
};

TEST(SimulationTests, UsesMockedInputValuesInOrder) {
    using ::testing::InSequence;
    using ::testing::Return;
    MockInputSignal signal;
    {
        InSequence sequence;
        EXPECT_CALL(signal, valueAt(0)).WillOnce(Return(1.0));
        EXPECT_CALL(signal, valueAt(1)).WillOnce(Return(0.0));
        EXPECT_CALL(signal, valueAt(2)).WillOnce(Return(1.0));
    }
    LinearModel model;
    const auto points = runSimulation(model, signal, 2);
    ASSERT_EQ(points.size(), 3U);
    EXPECT_DOUBLE_EQ(points[0].u, 1.0);
    EXPECT_DOUBLE_EQ(points[1].u, 0.0);
    EXPECT_DOUBLE_EQ(points[2].u, 1.0);
    EXPECT_DOUBLE_EQ(points[0].y, 0.0);
    EXPECT_DOUBLE_EQ(points[1].y, 0.5);
    EXPECT_DOUBLE_EQ(points[2].y, 0.4);
}

TEST(SimulationTests, ProducesStepsPlusOneSamplesAndResetsModel) {
    StepSignal signal;
    LinearModel model;
    model.nextStep(10.0, 1.0);
    const auto points = runSimulation(model, signal, 4);
    EXPECT_EQ(points.size(), 5U);
    EXPECT_DOUBLE_EQ(points.front().y, 0.0);
    EXPECT_EQ(points.front().k, 0U);
    EXPECT_EQ(points.back().k, 4U);
}

TEST(SimulationTests, DifferentialModelUsesItsOwnTimeStep) {
    StepSignal signal;
    DifferentialModel model(0.5, 0.1);
    const auto points = runSimulation(model, signal, 1);
    ASSERT_EQ(points.size(), 2U);
    EXPECT_NEAR(points[1].t, 0.1, 1e-12);
    EXPECT_NEAR(points[1].y, 0.95, 1e-12);
}


TEST(SimulationTests, ZeroStepsProducesInitialSampleOnly) {
    StepSignal signal;
    LinearModel model;
    const auto points = runSimulation(model, signal, 0);
    ASSERT_EQ(points.size(), 1U);
    EXPECT_EQ(points.front().k, 0U);
    EXPECT_DOUBLE_EQ(points.front().t, 0.0);
    EXPECT_DOUBLE_EQ(points.front().y, 0.0);
}

TEST(SimulationTests, HarmonicSignalIsPassedToModelAndRecorded) {
    HarmonicSignal signal;
    LinearModel model;
    const auto points = runSimulation(model, signal, 2);
    ASSERT_EQ(points.size(), 3U);
    EXPECT_DOUBLE_EQ(points[0].u, 0.0);
    EXPECT_NEAR(points[1].u, std::sin(1.0), 1e-12);
    EXPECT_NEAR(points[2].u, std::sin(2.0), 1e-12);
}
