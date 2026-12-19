#include "input_signal.h"
#include "model.h"
#include "simulator.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <vector>

using ::testing::_;
using ::testing::Return;

class MockInputSignal : public InputSignal {
public:
    MOCK_METHOD(double, value, (int step), (const, override));
    MOCK_METHOD(std::string, title, (), (const, override));
};

// Проверяем, что Simulator корректно вызывает signal.value() N раз
TEST(MockSignalTest, SimulatorCallsSignalNTimes) {
    MockInputSignal mockSignal;
    EXPECT_CALL(mockSignal, value(_))
        .Times(5)
        .WillRepeatedly(Return(1.0));

    const DelayModel model(0.5, 1.0, 1);
    const Simulator simulator;
    const auto result = simulator.run(model, mockSignal, 5, 0.0);

    EXPECT_EQ(result.output.size(), 6u);
    // y[0]=0, y[1]=0.5·0 + 1·u[-1]=0, y[2]=0.5·0 + 1·u[0]=1,
    // y[3]=0.5·1 + 1·u[1]=1.5, y[4]=0.5·1.5 + 1·u[2]=1.75
    EXPECT_DOUBLE_EQ(result.output[0], 0.0);
    EXPECT_DOUBLE_EQ(result.output[1], 0.0);
    EXPECT_DOUBLE_EQ(result.output[2], 1.0);
    EXPECT_DOUBLE_EQ(result.output[3], 1.5);
    EXPECT_DOUBLE_EQ(result.output[4], 1.75);
}

TEST(MockSignalTest, ImpulseSignalBehaviorViaMock) {
    MockInputSignal mockSignal;
    EXPECT_CALL(mockSignal, value(0)).WillOnce(Return(1.0));
    EXPECT_CALL(mockSignal, value(::testing::Gt(0)))
        .WillRepeatedly(Return(0.0));

    const DelayModel model(0.5, 1.0, 1);
    const Simulator simulator;
    const auto result = simulator.run(model, mockSignal, 3, 0.0);

    EXPECT_DOUBLE_EQ(result.input[0], 1.0);
    EXPECT_DOUBLE_EQ(result.input[1], 0.0);
    EXPECT_DOUBLE_EQ(result.input[2], 0.0);
}

TEST(MockSignalTest, HarmonicSignalBehaviorViaMock) {
    MockInputSignal mockSignal;
    EXPECT_CALL(mockSignal, value(_))
        .Times(3)
        .WillOnce(Return(0.0))
        .WillOnce(Return(0.5))
        .WillOnce(Return(-0.25));

    const DelayModel model(0.5, 1.0, 1);
    const Simulator simulator;
    const auto result = simulator.run(model, mockSignal, 3, 0.0);

    EXPECT_DOUBLE_EQ(result.input[0], 0.0);
    EXPECT_DOUBLE_EQ(result.input[1], 0.5);
    EXPECT_DOUBLE_EQ(result.input[2], -0.25);
}