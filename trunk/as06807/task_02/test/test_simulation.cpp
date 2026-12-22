#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cmath>
#include <memory>
#include <vector>

#include "LinearModel.h"
#include "simulation.h"

using ::testing::ElementsAre;
using ::testing::Return;

namespace
{
class MockModel : public Model
{
public:
    MOCK_METHOD(std::vector<double>, calculate,
                (const std::vector<double>& u), (override));
    MOCK_METHOD(std::vector<std::complex<double>>, characteristicRoots,
                (), (const, override));
};
} // namespace

TEST(SimulationMockTest, PassesStepSignalToModel)
{
    auto mock = std::make_unique<MockModel>();
    MockModel* raw = mock.get();

    EXPECT_CALL(*raw, calculate(ElementsAre(1.0, 1.0, 1.0)))
        .WillOnce(Return(std::vector<double>{10.0, 20.0, 30.0}));

    Simulation sim(3, InputType::Step, "MockModel", std::move(mock));
    const SimulationResult result = sim.run();

    EXPECT_EQ(result.modelName, "MockModel");
    EXPECT_EQ(result.y, (std::vector<double>{10.0, 20.0, 30.0}));
}

TEST(SimulationMockTest, PassesImpulseSignalToModel)
{
    auto mock = std::make_unique<MockModel>();
    MockModel* raw = mock.get();

    EXPECT_CALL(*raw, calculate(ElementsAre(1.0, 0.0, 0.0)))
        .WillOnce(Return(std::vector<double>{1.0, 1.0, 1.0}));

    Simulation sim(3, InputType::Impulse, "MockModel", std::move(mock));
    EXPECT_EQ(sim.run().y, (std::vector<double>{1.0, 1.0, 1.0}));
}

TEST(SimulationMockTest, PassesHarmonicSignalToModel)
{
    auto mock = std::make_unique<MockModel>();
    MockModel* raw = mock.get();

    EXPECT_CALL(*raw, calculate(ElementsAre(
                        std::sin(0.0), std::sin(1.0), std::sin(2.0))))
        .WillOnce(Return(std::vector<double>{0.0, 0.0, 0.0}));

    Simulation sim(3, InputType::Harmonic, "MockModel", std::move(mock));
    EXPECT_EQ(sim.run().y, (std::vector<double>{0.0, 0.0, 0.0}));
}

struct SimulationCase
{
    double a;
    double b1;
    double b2;
    double b3;
    int steps;
    InputType type;
    std::vector<double> expected;
};

class LinearSimulationTest : public ::testing::TestWithParam<SimulationCase>
{
};

TEST_P(LinearSimulationTest, MatchesHandCalculatedOutput)
{
    const SimulationCase& p = GetParam();
    Simulation sim(p.steps, p.type, "LinearModel",
                   std::make_unique<LinearModel>(p.a, p.b1, p.b2, p.b3));

    const SimulationResult result = sim.run();

    ASSERT_EQ(result.y.size(), p.expected.size());
    for (std::size_t i = 0; i < p.expected.size(); ++i)
        EXPECT_NEAR(result.y[i], p.expected[i], 1e-12) << "step " << i;
}

INSTANTIATE_TEST_SUITE_P(
    LinearModelCases,
    LinearSimulationTest,
    ::testing::Values(
        SimulationCase{0.5, 1.0, 0.0, 0.0, 3, InputType::Step,
                       {1.0, 1.5, 1.75}},
        SimulationCase{0.5, 0.0, 1.0, 0.0, 3, InputType::Impulse,
                       {0.0, 1.0, 0.5}},
        SimulationCase{0.0, 1.0, 1.0, 1.0, 3, InputType::Step,
                       {1.0, 2.0, 3.0}},
        SimulationCase{0.0, 1.0, 0.0, 0.0, 3, InputType::Harmonic,
                       {0.0, std::sin(1.0), std::sin(2.0)}},
        SimulationCase{0.9, 1.0, 0.0, 0.0, 4, InputType::Step,
                       {1.0, 1.9, 2.71, 3.439}}));
