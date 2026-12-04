#include <gtest/gtest.h>

#include <stdexcept>

#include "NonlinearModel22.h"

namespace {
constexpr double kTol = 1e-12;
}

TEST(NonlinearModel22Test, BoundaryValuesAtUmaxAndUmin) {
    NonlinearModel22 model(0.0, 2.0, -3.0, 5.0);

    // Точно на границах насыщения u = Umax и u = Umin.
    EXPECT_NEAR(model.step(5.0), 10.0, kTol);
    model.reset();
    EXPECT_NEAR(model.step(-3.0), -6.0, kTol);
}

TEST(NonlinearModel22Test, ClampsAboveUmaxAndBelowUmin) {
    NonlinearModel22 model(0.0, 1.5, -2.0, 4.0);

    EXPECT_NEAR(model.step(10.0), 6.0, kTol);   // sat(10) = 4 => 1.5*4
    model.reset();
    EXPECT_NEAR(model.step(-10.0), -3.0, kTol); // sat(-10) = -2 => 1.5*(-2)
}

TEST(NonlinearModel22Test, LinearInsideBoundsAndWithStateMemory) {
    NonlinearModel22 model(0.5, 1.0, -5.0, 5.0, 0.0);

    EXPECT_NEAR(model.step(2.0), 2.0, kTol);   // 0.5*0 + 2
    EXPECT_NEAR(model.step(10.0), 6.0, kTol);  // 0.5*2 + 5
}

TEST(NonlinearModel22Test, RejectsInvalidSaturationBounds) {
    EXPECT_THROW(NonlinearModel22(0.5, 1.0, 5.0, -5.0), std::invalid_argument);
}

TEST(NonlinearModel22Test, RestInvariantAndMetadata) {
    NonlinearModel22 model(0.6, 1.0, -2.0, 2.0);
    EXPECT_EQ(model.name(), "Модель 2.2");
    EXPECT_EQ(model.csvName(), "Model 2.2");
    EXPECT_FALSE(model.isLinear());
    EXPECT_DOUBLE_EQ(model.uMin(), -2.0);
    EXPECT_DOUBLE_EQ(model.uMax(), 2.0);
    EXPECT_NE(model.equation().find("sat"), std::string::npos);

    for (int i = 0; i < 8; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
    }
}
