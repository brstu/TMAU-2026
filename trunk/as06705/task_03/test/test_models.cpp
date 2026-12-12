#include "Models.hpp"
#include <gtest/gtest.h>

TEST(Models, LinearThirdOrderFirstStep) {
    ThirdOrderLinear model(0,0,0,2);
    EXPECT_DOUBLE_EQ(model.step(3),6);
}
TEST(Models, LogisticMapFirstStep) {
    LogisticMap model(2,0.25,0,0.25);
    EXPECT_DOUBLE_EQ(model.step(2),0.875);
}
TEST(Models, OffsetODEEulerStep) {
    OffsetODE model(1,0,0.1,0);
    EXPECT_DOUBLE_EQ(model.step(2),0.2);
}
TEST(Models, ResetRestoresInitialState) {
    OffsetODE model(1,0,0.1,2);
    model.step(1); model.reset();
    EXPECT_DOUBLE_EQ(model.step(0),1.8);
}
