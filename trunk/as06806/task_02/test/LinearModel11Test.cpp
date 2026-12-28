#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "LinearModel11.h"

namespace {
constexpr double kTol = 1e-12;
}

TEST(LinearModel11Test, ManualStepResponse) {
    LinearModel11 model(0.5, 1.0);
    EXPECT_NEAR(model.step(1.0), 1.0, kTol);
    EXPECT_NEAR(model.step(1.0), 1.5, kTol);
    EXPECT_NEAR(model.step(1.0), 1.75, kTol);
    EXPECT_NEAR(model.step(1.0), 1.875, kTol);
}

TEST(LinearModel11Test, ResetRestoresInitialState) {
    LinearModel11 model(0.5, 1.0, 2.0);
    EXPECT_NEAR(model.step(1.0), 2.0, kTol);
    EXPECT_NEAR(model.step(1.0), 2.0, kTol);

    model.reset();
    EXPECT_NEAR(model.step(0.0), 1.0, kTol);
}

TEST(LinearModel11Test, MetadataAndPole) {
    LinearModel11 model(0.75, 2.0);
    EXPECT_EQ(model.name(), "Модель 1.1");
    EXPECT_EQ(model.csvName(), "Model 1.1");
    EXPECT_TRUE(model.isLinear());
    ASSERT_EQ(model.poles().size(), 1u);
    EXPECT_NEAR(model.poles()[0].real(), 0.75, kTol);
    EXPECT_NEAR(model.poles()[0].imag(), 0.0, kTol);
    EXPECT_NE(model.equation().find("z -"), std::string::npos);
}

TEST(LinearModel11Test, RestStateInvariant) {
    LinearModel11 model(0.8, 1.5, 0.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
    }
}
