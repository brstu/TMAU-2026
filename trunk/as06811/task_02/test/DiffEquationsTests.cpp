#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

#include "DiffEquations.h"

TEST(DiffEquationsTests, Model34ManualEulerCalculation) {
    Model3_4 model(1.0, 0.1, 1.0);
    const std::vector<double> expected{0.9, 0.819, 0.7519239, 0.695384955, 0.647028931};

    for (double target : expected) {
        EXPECT_NEAR(model.nextValue(123.0), target, 1e-6);
    }
}

TEST(DiffEquationsTests, Model34MatchesAnalyticSolutionForSmallStep) {
    const double a = 1.0;
    const double y0 = 1.0;
    const double tEnd = 1.0;
    const int steps = 1000;
    const double dt = tEnd / steps;

    Model3_4 model(a, dt, y0);
    double y = y0;
    for (int i = 0; i < steps; ++i) {
        y = model.nextValue(0.0);
    }

    const double exact = y0 / (1.0 + a * y0 * tEnd);
    EXPECT_NEAR(y, exact, 5e-4);
}

TEST(DiffEquationsTests, Model34EulerErrorDecreasesLinearlyWithDeltaT) {
    const double exact = 1.0 / 2.0;

    auto runWithDt = [](double dt, int steps) {
        Model3_4 m(1.0, dt, 1.0);
        double y = 1.0;
        for (int i = 0; i < steps; ++i) {
            y = m.nextValue(1.0);
        }
        return y;
    };

    const double errCoarse = std::fabs(runWithDt(0.05, 20) - exact);
    const double errFine = std::fabs(runWithDt(0.005, 200) - exact);
    EXPECT_LT(errFine, errCoarse * 0.15);
}

TEST(DiffEquationsTests, Model34RestStateAtZeroInitialCondition) {
    Model3_4 model(2.5, 0.1, 0.0);
    for (int i = 0; i < 10; ++i) {
        EXPECT_DOUBLE_EQ(model.nextValue(10.0), 0.0);
    }
}

TEST(DiffEquationsTests, Model34ResetRestoresInitialValueY0) {
    Model3_4 model(1.0, 0.1, 1.0);
    EXPECT_NEAR(model.nextValue(0.0), 0.9, 1e-9);
    EXPECT_NEAR(model.nextValue(0.0), 0.819, 1e-9);

    model.reset();
    EXPECT_NEAR(model.nextValue(0.0), 0.9, 1e-9);
}

TEST(DiffEquationsTests, Model34MetadataAndValidation) {
    Model3_4 model(1.5, 0.2, 0.8);
    EXPECT_FALSE(model.supportsStabilityCheck());
    EXPECT_EQ(model.title(), "Модель 3.4");
    EXPECT_EQ(model.csvName(), "Model 3.4");
    EXPECT_FALSE(model.formula().empty());
    EXPECT_DOUBLE_EQ(model.a(), 1.5);
    EXPECT_DOUBLE_EQ(model.deltaT(), 0.2);
    EXPECT_DOUBLE_EQ(model.y0(), 0.8);

    EXPECT_THROW(Model3_4(1.0, 0.0, 1.0), std::invalid_argument);
    EXPECT_THROW(Model3_4(1.0, -0.1, 1.0), std::invalid_argument);
    EXPECT_THROW(Model3_4(std::numeric_limits<double>::quiet_NaN(), 0.1, 1.0), std::invalid_argument);
}
