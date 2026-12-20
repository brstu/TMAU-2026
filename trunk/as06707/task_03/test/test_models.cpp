#include <gtest/gtest.h>
#include <cmath>
#include "../src/Model1_1.h"
#include "../src/Model2_5.h"
#include "../src/Model3_9.h"

TEST(ModelTests, LinearStep) {
    Model1_1 m(0.5, 2.0, 0.0);
    EXPECT_DOUBLE_EQ(m.update(1.0), 2.0);
    EXPECT_DOUBLE_EQ(m.update(1.0), 3.0);
}

TEST(ModelTests, LinearDisturbance) {
    Model1_1 m(0.5, 2.0, 0.0);
    EXPECT_DOUBLE_EQ(m.update(1.0, 0.5), 3.0);
}

TEST(ModelTests, NonlinearStep) {
    Model2_5 m(0.5, 1.0, 0.0);
    EXPECT_NEAR(m.update(1.0), 1.0 - std::exp(-1.0), 1e-12);
}

TEST(ModelTests, DiffEulerStep) {
    Model3_9 m(2.0, 1.0, 0.0);
    EXPECT_NEAR(m.update(1.0), 2.0 * std::tanh(1.0), 1e-12);
}

TEST(ModelTests, ResetRestoresInitial) {
    Model1_1 m(0.5, 2.0, 1.0);
    m.update(1.0);
    m.reset();
    EXPECT_DOUBLE_EQ(m.get_output(), 1.0);
}