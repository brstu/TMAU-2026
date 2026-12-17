#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "../src/SimulationEngine.h"
#include "MockPlant.h"

using ::testing::Return;

TEST(EngineTests, StepLogic) {
    MockPlant plant;
    PIDController pid(1.0, 0.0, 0.0);
    
    EXPECT_CALL(plant, get_output()).WillOnce(Return(0.0));
    EXPECT_CALL(plant, update(2.5)).WillOnce(Return(0.5)); // e=2.5, u=2.5
    
    SimulationEngine eng(plant, pid);
    auto step = eng.do_step(2.5);
    
    EXPECT_DOUBLE_EQ(step.e, 2.5);
    EXPECT_DOUBLE_EQ(step.u, 2.5);
    EXPECT_DOUBLE_EQ(step.y, 0.5);
}