#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "NonlinearModel21.h"

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kTol = 1e-9;

std::vector<double> runSteps(Model& model, const std::vector<double>& inputs) {
    std::vector<double> out;
    for (double u : inputs) {
        out.push_back(model.step(u));
    }
    return out;
}
}

TEST(NonlinearModel21Test, ManualStepResponseWithoutSineTerm) {
    NonlinearModel21 model(0.5, 0.1, 1.0, 0.0);
    const auto y = runSteps(model, {1.0, 1.0, 1.0, 1.0});

    EXPECT_NEAR(y[0], 1.0, kTol);
    EXPECT_NEAR(y[1], 1.5, kTol);
    EXPECT_NEAR(y[2], 1.65, kTol);
    EXPECT_NEAR(y[3], 1.6, kTol);
}

TEST(NonlinearModel21Test, ManualStepResponseWithSineTerm) {
    NonlinearModel21 model(0.5, 0.1, 1.0, 0.5);
    const auto y = runSteps(model, {1.0, 1.0, 1.0, 1.0, 1.0});

    EXPECT_NEAR(y[0], 1.000000, 1e-6);
    EXPECT_NEAR(y[1], 1.920735, 1e-6);
    EXPECT_NEAR(y[2], 2.281103, 1e-6);
    EXPECT_NEAR(y[3], 2.192365, 1e-6);
    EXPECT_NEAR(y[4], 1.996575, 1e-6);
}

TEST(NonlinearModel21Test, SineTermUsesPreviousInputAndResetWorks) {
    NonlinearModel21 model(0.0, 0.0, 0.0, 1.0);
    const auto y = runSteps(model, {0.5, 2.0, 0.0});

    EXPECT_NEAR(y[0], 0.0, kTol);
    EXPECT_NEAR(y[1], std::sin(0.5), kTol);
    EXPECT_NEAR(y[2], std::sin(2.0), kTol);

    model.reset();
    EXPECT_NEAR(model.step(0.5), 0.0, kTol);
    EXPECT_NEAR(model.step(0.0), std::sin(0.5), kTol);
}

TEST(NonlinearModel21Test, SineNonlinearityBoundaryPoints) {
    struct Case { double uPrev; double expected; };
    const Case cases[] = {
        {0.0, 0.0},
        {kPi / 2.0, 1.0},
        {-kPi / 2.0, -1.0},
        {kPi, 0.0},
        {-kPi, 0.0},
    };

    for (const auto& c : cases) {
        NonlinearModel21 model(0.0, 0.0, 0.0, 1.0, 0.0, 0.0, c.uPrev);
        EXPECT_NEAR(model.step(0.0), c.expected, 1e-12);
    }
}

TEST(NonlinearModel21Test, QuadraticTermIsEvenInPreviousOutput) {
    NonlinearModel21 positive(0.0, 0.5, 0.0, 0.0, 0.0, 2.0, 0.0);
    NonlinearModel21 negative(0.0, 0.5, 0.0, 0.0, 0.0, -2.0, 0.0);

    EXPECT_NEAR(positive.step(0.0), -2.0, kTol);
    EXPECT_NEAR(negative.step(0.0), -2.0, kTol);
}

TEST(NonlinearModel21Test, MetadataAndRestInvariant) {
    NonlinearModel21 model(0.5, 0.1, 1.0, 0.5);
    EXPECT_EQ(model.name(), "Модель 2.1");
    EXPECT_EQ(model.csvName(), "Model 2.1");
    EXPECT_FALSE(model.isLinear());
    EXPECT_TRUE(model.poles().empty());
    EXPECT_NE(model.equation().find("sin"), std::string::npos);

    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.step(0.0), 0.0);
    }
}
