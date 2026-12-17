#include <gtest/gtest.h>
#include "../src/Model1_1.h"
#include "../src/Model2_5.h"

TEST(ModelTests, LinearStep) {
    Model1_1 m(0.5, 2.0, 0.0);
    EXPECT_DOUBLE_EQ(m.update(1.0), 2.0); // 0.5*0 + 2*1
    EXPECT_DOUBLE_EQ(m.update(1.0), 3.0); // 0.5*2 + 2*1
}

TEST(ModelTests, NonLinearStep) {
    Model2_5 m(0.5, 1.0, 0.0);
    EXPECT_NEAR(m.update(0.0), 0.0, 1e-5); // sign(0) -> 0
}