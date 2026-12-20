#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cmath>
#include "../src/SimulationEngine.h"
#include "../src/Model1_1.h"
#include "MockPlant.h"

using ::testing::_;
using ::testing::Return;

TEST(EngineTests, StepLogic) {
    MockPlant plant;
    PIDController pid(1.0, 0.0, 0.0, 1.0, -10.0, 10.0);

    EXPECT_CALL(plant, get_output()).WillOnce(Return(0.0));
    EXPECT_CALL(plant, update(2.5, 0.0)).WillOnce(Return(0.5));

    SimulationEngine eng(plant, pid, 1.0);
    const SimStep s = eng.do_step(2.5);

    EXPECT_EQ(s.step, 0);
    EXPECT_DOUBLE_EQ(s.time, 0.0);
    EXPECT_DOUBLE_EQ(s.w, 2.5);
    EXPECT_DOUBLE_EQ(s.e, 2.0);  // ошибка после шага: 2.5 - 0.5
    EXPECT_DOUBLE_EQ(s.u, 2.5);
    EXPECT_DOUBLE_EQ(s.y, 0.5);
}

TEST(EngineTests, RunFixedStepsCount) {
    MockPlant plant;
    PIDController pid(0.5, 0.0, 0.0, 1.0, -10.0, 10.0);

    EXPECT_CALL(plant, get_output()).WillOnce(Return(0.0));
    EXPECT_CALL(plant, update(_, _)).Times(5).WillRepeatedly(Return(1.0));

    SimulationEngine eng(plant, pid, 1.0);
    const auto data = eng.run_mode_a(2.0, 5);

    ASSERT_EQ(data.size(), 5u);
    EXPECT_EQ(data.front().step, 0);
    EXPECT_EQ(data.back().step, 4);
}

TEST(EngineTests, ModeBStopsWhenErrorSmall) {
    Model1_1 plant(0.5, 2.0, 0.0);
    PIDController pid(0.1, 0.05, 0.01, 1.0, -100.0, 100.0);
    SimulationEngine eng(plant, pid, 1.0);

    const auto data = eng.run_mode_b(25.0, 0.5, 5000, 0.0, 3);

    EXPECT_LT(data.size(), 5000u);
    EXPECT_GT(data.size(), 5u);
    for (std::size_t i = data.size() - 3; i < data.size(); ++i) {
        EXPECT_LT(std::abs(data[i].e), 0.5);
    }
}