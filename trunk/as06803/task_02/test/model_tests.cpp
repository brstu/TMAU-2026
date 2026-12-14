#include "Model.h"

#include <gtest/gtest.h>

#include <cmath>

TEST(LinearModel18Test, CalculatesNextStepFromCurrentAndPreviousValues) {
    const LinearModel18 model(0.5, 0.2, 0.3, 0.1);
    EXPECT_DOUBLE_EQ(model.nextStep(2.0, 1.0, 3.0, 4.0, 0.1), 2.5);
}

TEST(LinearModel18Test, ReturnsCorrectModelName) {
    const LinearModel18 model(0.5, 0.2, 0.3, 0.1);
    EXPECT_NE(model.name().find("Model 1.8"), std::string::npos);
}

TEST(NonlinearModel210Test, CalculatesHyperbolicTangentModel) {
    const NonlinearModel210 model(0.8, 0.2);
    const double expected = 0.8 * std::tanh(0.5) + 0.2 * 8.0;
    EXPECT_NEAR(model.nextStep(0.5, 0.0, 2.0, 0.0, 0.1), expected, 1e-12);
}

TEST(NonlinearModel210Test, ZeroStateAndInputRemainAtRest) {
    const NonlinearModel210 model(0.8, 0.2);
    EXPECT_DOUBLE_EQ(model.nextStep(0.0, 0.0, 0.0, 0.0, 0.1), 0.0);
}

TEST(NonlinearModel210Test, ReturnsCorrectModelName) {
    const NonlinearModel210 model(0.8, 0.2);
    EXPECT_NE(model.name().find("Model 2.10"), std::string::npos);
}

TEST(DifferentialModel32Test, PerformsOneEulerStep) {
    const DifferentialModel32 model(0.5);
    EXPECT_DOUBLE_EQ(model.nextStep(2.0, 0.0, 3.0, 0.0, 0.1), 2.15);
}

TEST(DifferentialModel32Test, ZeroInputKeepsStateUnchanged) {
    const DifferentialModel32 model(0.5);
    EXPECT_DOUBLE_EQ(model.nextStep(2.0, 0.0, 0.0, 0.0, 0.1), 2.0);
}

TEST(DifferentialModel32Test, ReturnsCorrectModelName) {
    const DifferentialModel32 model(0.5);
    EXPECT_NE(model.name().find("Model 3.2"), std::string::npos);
}

TEST(ModelTest, BaseModelIsStableByDefault) {
    class TestModel final : public Model {
    public:
        double nextStep(double, double, double, double, double) const override {
            return 0.0;
        }
        std::string name() const override { return "TestModel"; }
    };

    const TestModel model;
    EXPECT_TRUE(model.isStable());
    EXPECT_NE(model.stabilityInfo().find("не предусмотрена"), std::string::npos);
}
