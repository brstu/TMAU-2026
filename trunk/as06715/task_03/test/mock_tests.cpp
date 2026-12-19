#include "model.h"
#include "pid_controller.h"
#include "simulator.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

using ::testing::_;
using ::testing::Return;

class MockModel : public DynamicModel {
public:
    MOCK_METHOD(double, calculateNext,
        (int step, const std::vector<double>& y, const std::vector<double>& u),
        (const, override));
    MOCK_METHOD(std::string, name, (), (const, override));
    MOCK_METHOD(std::string, number, (), (const, override));
    MOCK_METHOD(std::string, formula, (), (const, override));
};

TEST(MockModelTest, SimulatorCallsCalculateNextMaxStepsTimes) {
    MockModel model;
    EXPECT_CALL(model, calculateNext(_, _, _))
        .Times(10)                    // 5 шагов × 2 контура (замкнутый + разомкнутый)
        .WillRepeatedly(Return(1.0));

    PIDController pid({ 1.0, 0.0, 0.0, -100.0, 100.0 });
    SimulationConfig cfg;
    cfg.maxSteps = 5;
    cfg.setpoint = 1.0;

    const auto result = Simulator{}.run(model, pid, cfg);
    EXPECT_EQ(result.points.size(), 6u);
}