#include "InputSignal.h"
#include "Models.h"
#include "Simulator.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cmath>
#include <string>
#include <vector>

using ::testing::_;
using ::testing::Invoke;
using ::testing::Return;

namespace {

class MockSignal : public InputSignal {
public:
    MOCK_METHOD(std::string, name, (), (const, override));
    MOCK_METHOD(double, valueAt, (int), (const, override));
};

class MockModel : public Model {
public:
    MOCK_METHOD(std::string, name, (), (const, override));
    MOCK_METHOD(std::string, formula, (), (const, override));
    MOCK_METHOD(double, nextStep,
                (int, const std::vector<double>&, const std::vector<double>&, double),
                (const, override));
};

}  // namespace

TEST(MockTests, SimulatorRequestsEverySignalValue) {
    MockSignal signal;
    EXPECT_CALL(signal, valueAt(0)).WillOnce(Return(1.0));
    EXPECT_CALL(signal, valueAt(1)).WillOnce(Return(0.5));

    const Model24Nonlinear model(0.5, 1.0);
    const SimulationResult result = Simulator::run(model, signal, 2);

    const double expectedY1 = std::log1p(1.0);
    const double expectedY2 = 0.5 * expectedY1 * std::cos(expectedY1) + std::log1p(0.5);
    EXPECT_NEAR(result.output[1], expectedY1, 1e-12);
    EXPECT_NEAR(result.output[2], expectedY2, 1e-12);
}

TEST(MockTests, SimulatorCallsModelWithPreviousOutput) {
    MockModel model;
    EXPECT_CALL(model, nextStep(0, _, _, 1.0)).WillOnce(Return(2.0));
    EXPECT_CALL(model, nextStep(1, _, _, 1.0))
        .WillOnce(Invoke([](int,
                            const std::vector<double>& y,
                            const std::vector<double>&,
                            double) {
            EXPECT_DOUBLE_EQ(y.at(1), 2.0);
            return 4.0;
        }));

    const StepSignal signal;
    const SimulationResult result = Simulator::run(model, signal, 2);

    EXPECT_DOUBLE_EQ(result.output[1], 2.0);
    EXPECT_DOUBLE_EQ(result.output[2], 4.0);
}

TEST(MockTests, SimulatorCallsModelExactlyOncePerStep) {
    MockModel model;
    EXPECT_CALL(model, nextStep(_, _, _, 1.0)).Times(3).WillRepeatedly(Return(1.0));

    const StepSignal signal;
    const SimulationResult result = Simulator::run(model, signal, 3);

    EXPECT_TRUE(result.finite);
    EXPECT_DOUBLE_EQ(result.output[3], 1.0);
}
