#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

#include "LinearModel19.h"
#include "Model.h"
#include "SignalGenerator.h"
#include "Simulator.h"

using ::testing::DoubleEq;
using ::testing::InSequence;
using ::testing::Invoke;
using ::testing::Return;
using ::testing::_;

namespace {

class MockSignalSource : public ISignalSource {
public:
    MOCK_METHOD(double, sample, (int tau), (const, override));
};

class MockModel : public Model {
public:
    MOCK_METHOD(double, step, (double u), (override));
    MOCK_METHOD(void, reset, (), (override));
    MOCK_METHOD(std::string, name, (), (const, override));
    MOCK_METHOD(std::string, csvName, (), (const, override));
    MOCK_METHOD(std::string, equation, (), (const, override));
};

}

TEST(MockModelTest, SignalSourceIsCalledInOrder) {
    MockSignalSource source;
    LinearModel19 model(0.5, 0.2, 0.1, 1.0);

    {
        InSequence seq;
        EXPECT_CALL(source, sample(0)).WillOnce(Return(1.0));
        EXPECT_CALL(source, sample(1)).WillOnce(Return(0.0));
        EXPECT_CALL(source, sample(2)).WillOnce(Return(-1.0));
    }

    const auto points = Simulator::run(model, source, 3);
    ASSERT_EQ(points.size(), 3u);
    EXPECT_NEAR(points[0].y, 1.0, 1e-12);
    EXPECT_NEAR(points[1].y, 0.5, 1e-12);
    EXPECT_NEAR(points[2].y, -0.55, 1e-12);
}

TEST(MockModelTest, MockModelReceivesExactInputs) {
    MockSignalSource source;
    MockModel model;

    {
        InSequence seq;
        EXPECT_CALL(source, sample(0)).WillOnce(Return(3.5));
        EXPECT_CALL(model, step(DoubleEq(3.5))).WillOnce(Return(10.0));
        EXPECT_CALL(source, sample(1)).WillOnce(Return(-2.0));
        EXPECT_CALL(model, step(DoubleEq(-2.0))).WillOnce(Return(20.0));
    }

    const auto points = Simulator::run(model, source, 2);
    ASSERT_EQ(points.size(), 2u);
    EXPECT_DOUBLE_EQ(points[0].y, 10.0);
    EXPECT_DOUBLE_EQ(points[1].y, 20.0);
}

TEST(MockModelTest, DivergenceAndNanThrowRuntimeError) {
    MockSignalSource source;
    MockModel model;

    EXPECT_CALL(source, sample(_)).WillRepeatedly(Return(1.0));
    EXPECT_CALL(model, step(_))
        .WillOnce(Return(1.0))
        .WillOnce(Return(2.0 * kDivergenceLimit));
    EXPECT_THROW(Simulator::run(model, source, 4), std::runtime_error);

    MockModel nanModel;
    EXPECT_CALL(nanModel, step(_)).WillOnce(Return(std::numeric_limits<double>::quiet_NaN()));
    EXPECT_THROW(Simulator::run(nanModel, source, 2), std::runtime_error);
}

TEST(MockModelTest, ControlModesTestedWithPassThroughMockModel) {
    auto capture = [](SignalType type, int n) {
        MockModel model;
        ON_CALL(model, step(_)).WillByDefault(Invoke([](double u) { return u; }));
        EXPECT_CALL(model, step(_)).Times(n);

        SignalGenerator gen(type);
        std::vector<double> seen;
        for (const auto& pt : Simulator::run(model, gen, n)) {
            seen.push_back(pt.y);
        }
        return seen;
    };

    EXPECT_EQ(capture(SignalType::Step, 4), (std::vector<double>{1, 1, 1, 1}));
    EXPECT_EQ(capture(SignalType::Impulse, 4), (std::vector<double>{1, 0, 0, 0}));

    const auto harmonic = capture(SignalType::Harmonic, 5);
    for (int i = 0; i < 5; ++i) {
        EXPECT_NEAR(harmonic[static_cast<std::size_t>(i)], std::sin(static_cast<double>(i)), 1e-12);
    }
}
