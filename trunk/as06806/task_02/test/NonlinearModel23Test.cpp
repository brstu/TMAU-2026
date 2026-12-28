#include <gtest/gtest.h>

#include <stdexcept>

#include "NonlinearModel23.h"

namespace {
constexpr double kTol = 1e-12;
}

TEST(NonlinearModel23Test, BoundaryValuesAtPlusAndMinusDelta) {
    NonlinearModel23 model(0.0, 2.0, 1.5);

    // Точки u = delta и u = -delta дают 0 на выходе зоны нечувствительности.
    EXPECT_DOUBLE_EQ(model.step(1.5), 0.0);
    EXPECT_DOUBLE_EQ(model.step(-1.5), 0.0);
    EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
    EXPECT_DOUBLE_EQ(model.step(1.0), 0.0);
    EXPECT_DOUBLE_EQ(model.step(-1.0), 0.0);
}

TEST(NonlinearModel23Test, ActiveSlopeOutsideDeadzone) {
    NonlinearModel23 model(0.5, 2.0, 1.5);

    EXPECT_NEAR(model.step(3.5), 4.0, kTol);   // 0.5*0 + 2*(3.5 - 1.5) = 4
    EXPECT_NEAR(model.step(-3.5), -2.0, kTol); // 0.5*4 + 2*(-3.5 + 1.5) = -2

    model.reset();
    EXPECT_NEAR(model.step(-2.5), -2.0, kTol); // 2*(-2.5 + 1.5)
}

TEST(NonlinearModel23Test, RejectsNegativeDelta) {
    EXPECT_THROW(NonlinearModel23(0.5, 1.0, -0.1), std::invalid_argument);
}

TEST(NonlinearModel23Test, RestInvariantAndMetadata) {
    NonlinearModel23 model(0.7, 1.0, 0.5);
    EXPECT_EQ(model.name(), "Модель 2.3");
    EXPECT_EQ(model.csvName(), "Model 2.3");
    EXPECT_FALSE(model.isLinear());
    EXPECT_DOUBLE_EQ(model.delta(), 0.5);
    EXPECT_NE(model.equation().find("deadzone"), std::string::npos);

    for (int i = 0; i < 8; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
    }
}
