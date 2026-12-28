#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>

#include "ODEModel33.h"

namespace {
constexpr double kTol = 1e-9;
}

TEST(ODEModel33Test, ManualEulerSteps) {
    ODEModel33 model(1.0, 1.0, 0.2);

    EXPECT_NEAR(model.step(1.0), 0.2, kTol);
    EXPECT_NEAR(model.step(1.0), 0.36, kTol);
    EXPECT_NEAR(model.step(1.0), 0.488, kTol);
}

TEST(ODEModel33Test, MatchesClosedFormOfEulerScheme) {
    const double a = 2.0;
    const double b = 3.0;
    const double dt = 0.05;
    ODEModel33 model(a, b, dt);

    for (int n = 1; n <= 50; ++n) {
        const double y = model.step(1.0);
        const double expected = (b / a) * (1.0 - std::pow(1.0 - a * dt, n));
        EXPECT_NEAR(y, expected, 1e-12);
    }
}

TEST(ODEModel33Test, ApproximatesAnalyticSolutionForSmallStep) {
    const double a = 1.0;
    const double b = 1.0;
    const double dt = 0.001;
    ODEModel33 model(a, b, dt);

    double y = 0.0;
    for (int n = 0; n < 1000; ++n) {
        y = model.step(1.0);
    }

    const double analytic = (b / a) * (1.0 - std::exp(-a * 1.0));
    EXPECT_NEAR(y, analytic, 5e-4);
}

TEST(ODEModel33Test, EulerErrorIsFirstOrder) {
    auto errorAtOne = [](double dt) {
        ODEModel33 model(1.0, 1.0, dt);
        const int steps = static_cast<int>(std::lround(1.0 / dt));
        double y = 0.0;
        for (int i = 0; i < steps; ++i) {
            y = model.step(1.0);
        }
        return std::fabs(y - (1.0 - std::exp(-1.0)));
    };

    const double ratio = errorAtOne(0.01) / errorAtOne(0.005);
    EXPECT_GT(ratio, 1.8);
    EXPECT_LT(ratio, 2.2);
}

TEST(ODEModel33Test, FreeDecayResetAndRestInvariant) {
    ODEModel33 model(1.0, 0.0, 0.2, 1.0);
    for (int n = 1; n <= 5; ++n) {
        EXPECT_NEAR(model.step(0.0), std::pow(0.8, n), 1e-12);
    }

    model.reset();
    EXPECT_NEAR(model.step(0.0), 0.8, 1e-12);

    ODEModel33 zeroModel(1.0, 1.0, 0.2, 0.0);
    for (int i = 0; i < 8; ++i) {
        EXPECT_DOUBLE_EQ(zeroModel.step(0.0), 0.0);
    }
}

TEST(ODEModel33Test, RejectsNonPositiveDeltaTAndExposesPole) {
    EXPECT_THROW(ODEModel33(1.0, 1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(ODEModel33(1.0, 1.0, -0.1), std::invalid_argument);

    ODEModel33 model(1.0, 1.0, 0.2);
    EXPECT_EQ(model.name(), "Модель 3.3");
    EXPECT_EQ(model.csvName(), "Model 3.3");
    EXPECT_TRUE(model.isLinear());
    ASSERT_EQ(model.poles().size(), 1u);
    EXPECT_NEAR(model.poles()[0].real(), 0.8, 1e-12);
}
