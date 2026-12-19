#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "models.h"

#include <cmath>
#include <string>

class MockInputSignal : public InputSignal {
public:
    MOCK_METHOD(double, value, (int tau), (const, override));
    MOCK_METHOD(std::string, name, (), (const, override));
    MOCK_METHOD(std::string, fileSuffix, (), (const, override));
};

// --- Ступенчатое воздействие u(t) = 1 ---
TEST(SignalMockTest, StepSignalResponse) {
    ::testing::NiceMock<MockInputSignal> mock;
    ON_CALL(mock, value(::testing::_))
        .WillByDefault(::testing::Return(1.0));

    Model14 model(0.5, 1.0);
    auto rows = simulate(model, mock, 3, 1.0, 0.0, 0.0);

    ASSERT_EQ(rows.size(), 4u);
    EXPECT_NEAR(rows[0].output, 0.0, 1e-12);
    EXPECT_NEAR(rows[1].output, 1.0, 1e-12);
    EXPECT_NEAR(rows[2].output, 0.5, 1e-12);
    EXPECT_NEAR(rows[3].output, 0.25, 1e-12);
}

// --- Импульсное воздействие u(0) = 1, u(t>0) = 0 ---
TEST(SignalMockTest, ImpulseSignalResponse) {
    ::testing::NiceMock<MockInputSignal> mock;
    ON_CALL(mock, value(0))
        .WillByDefault(::testing::Return(1.0));
    ON_CALL(mock, value(::testing::Gt(0)))
        .WillByDefault(::testing::Return(0.0));

    Model14 model(0.5, 1.0);
    auto rows = simulate(model, mock, 3, 1.0, 0.0, 0.0);

    ASSERT_EQ(rows.size(), 4u);
    EXPECT_NEAR(rows[1].output, 1.0, 1e-12);
    EXPECT_NEAR(rows[2].output, -0.5, 1e-12);
    EXPECT_NEAR(rows[3].output, -0.25, 1e-12);
}

// --- Гармоническое воздействие u(t) = sin(t) ---
TEST(SignalMockTest, HarmonicSignalResponse) {
    ::testing::NiceMock<MockInputSignal> mock;
    ON_CALL(mock, value(::testing::_))
        .WillByDefault(::testing::Invoke(
            [](int tau) { return std::sin(static_cast<double>(tau)); }));

    Model14 model(0.5, 1.0);
    auto rows = simulate(model, mock, 2, 1.0, 0.0, 0.0);

    ASSERT_EQ(rows.size(), 3u);
    EXPECT_NEAR(rows[1].output, 0.0, 1e-12);
    EXPECT_NEAR(rows[2].output, std::sin(1.0), 1e-12);
}