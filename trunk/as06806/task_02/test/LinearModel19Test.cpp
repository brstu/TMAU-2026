#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "LinearModel19.h"

namespace {
constexpr double kTol = 1e-9;

std::vector<double> runSteps(Model& model, const std::vector<double>& inputs) {
    std::vector<double> out;
    for (double u : inputs) {
        out.push_back(model.step(u));
    }
    return out;
}
}

TEST(LinearModel19Test, ManualStepResponse) {
    LinearModel19 model(0.5, 0.2, 0.1, 1.0);
    const auto y = runSteps(model, {1.0, 1.0, 1.0, 1.0, 1.0});

    EXPECT_NEAR(y[0], 1.0, kTol);
    EXPECT_NEAR(y[1], 1.5, kTol);
    EXPECT_NEAR(y[2], 1.95, kTol);
    EXPECT_NEAR(y[3], 2.375, kTol);
    EXPECT_NEAR(y[4], 2.7275, kTol);
}

TEST(LinearModel19Test, ManualImpulseResponse) {
    LinearModel19 model(0.5, 0.2, 0.1, 1.0);
    const auto y = runSteps(model, {1.0, 0.0, 0.0, 0.0});

    EXPECT_NEAR(y[0], 1.0, kTol);
    EXPECT_NEAR(y[1], 0.5, kTol);
    EXPECT_NEAR(y[2], 0.45, kTol);
    EXPECT_NEAR(y[3], 0.425, kTol);
}

TEST(LinearModel19Test, NonZeroInitialStateAndReset) {
    LinearModel19 model(0.1, 0.2, 0.3, 0.4, 1.0, 2.0, 3.0);

    EXPECT_NEAR(model.step(1.0), 1.8, kTol);
    EXPECT_NEAR(model.step(0.0), 0.98, kTol);

    model.reset();
    EXPECT_NEAR(model.step(1.0), 1.8, kTol);
}

TEST(LinearModel19Test, SatisfiesSuperposition) {
    LinearModel19 m1(0.5, 0.2, 0.1, 1.0);
    LinearModel19 m2(0.5, 0.2, 0.1, 1.0);

    const std::vector<double> u = {1.0, -0.5, 0.25, 2.0, 0.0};
    for (double val : u) {
        EXPECT_NEAR(m2.step(2.0 * val), 2.0 * m1.step(val), kTol);
    }
}

TEST(LinearModel19Test, MetadataAndPoles) {
    LinearModel19 model(0.3, 0.13, -0.015, 1.0);
    EXPECT_EQ(model.name(), "Модель 1.9");
    EXPECT_EQ(model.csvName(), "Model 1.9");
    EXPECT_TRUE(model.isLinear());
    EXPECT_EQ(model.poles().size(), 3u);
    EXPECT_NE(model.equation().find("z^3"), std::string::npos);
}

TEST(LinearModel19Test, RestStateInvariant) {
    LinearModel19 model(0.5, 0.2, 0.1, 1.0);
    for (double y : runSteps(model, std::vector<double>(10, 0.0))) {
        EXPECT_DOUBLE_EQ(y, 0.0);
    }
}
