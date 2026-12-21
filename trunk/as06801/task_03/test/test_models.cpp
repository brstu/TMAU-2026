// Тесты моделей 1.3, 2.7 и 3.1 (вариант 13).
#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

#include "Model.h"
#include "test_utils.hpp"

using namespace tmau::as06801;
using test_utils::near;

// ---------------------------- Model 1.3 ----------------------------

TEST(LinearModel13Test, IdAndTitle) {
    LinearModel13 model;
    EXPECT_EQ(model.id(), "1.3");
    EXPECT_FALSE(model.title().empty());
}

TEST(LinearModel13Test, NextStepUsesBothPreviousOutputs) {
    const LinearModel13 model(0.5, 0.2, 0.5);
    EXPECT_TRUE(near(model.nextStep(4.0, 2.0, 3.0, 0.1), 0.5 * 4.0 + 0.2 * 2.0 + 0.5 * 3.0));
}

TEST(LinearModel13Test, ZeroInputWithZeroStateStaysZero) {
    const LinearModel13 model(0.5, 0.2, 0.5);
    EXPECT_DOUBLE_EQ(model.nextStep(0.0, 0.0, 0.0, 0.1), 0.0);
}

TEST(LinearModel13Test, IgnoresDtAndRoundsTheCoefficients) {
    const LinearModel13 model(-0.3, 0.1, 2.0);
    EXPECT_TRUE(near(model.nextStep(1.5, -2.0, 0.5, 0.001), model.nextStep(1.5, -2.0, 0.5, 10.0)));
}

TEST(LinearModel13Test, RejectsNonFiniteCoefficients) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    EXPECT_THROW(LinearModel13(nan, 0.2, 0.5), std::invalid_argument);
    EXPECT_THROW(LinearModel13(0.5, inf, 0.5), std::invalid_argument);
    EXPECT_THROW(LinearModel13(0.5, 0.2, -inf), std::invalid_argument);
}

TEST(LinearModel13Test, MatchesHandComputedSequence) {
    // y0 = 0, y_{-1} = 0, u = 1: y1 = 0.5, y2 = 0.25 + 0.2*0 + 0.5 = 0.75
    const LinearModel13 model(0.5, 0.2, 0.5);
    const double y1 = model.nextStep(0.0, 0.0, 1.0, 0.1);
    const double y2 = model.nextStep(y1, 0.0, 1.0, 0.1);
    EXPECT_TRUE(near(y1, 0.5));
    EXPECT_TRUE(near(y2, 0.75));
}

// ---------------------------- Model 2.7 ----------------------------

TEST(RelayModel27Test, IdAndTitle) {
    RelayModel27 model;
    EXPECT_EQ(model.id(), "2.7");
    EXPECT_FALSE(model.title().empty());
}

TEST(RelayModel27Test, RelaySwitchesAboveAndBelowThreshold) {
    EXPECT_DOUBLE_EQ(RelayModel27::relay(0.2, -1.0, 0.1), 1.0);
    EXPECT_DOUBLE_EQ(RelayModel27::relay(-0.2, 1.0, 0.1), -1.0);
}

TEST(RelayModel27Test, RelayKeepsHysteresisStateInsideBand) {
    // Внутри зоны |u| <= eps реле сохраняет знак текущего выхода y.
    EXPECT_DOUBLE_EQ(RelayModel27::relay(0.0, 1.0, 0.1), 1.0);
    EXPECT_DOUBLE_EQ(RelayModel27::relay(0.0, -0.5, 0.1), -1.0);
    EXPECT_DOUBLE_EQ(RelayModel27::relay(0.1, -1.0, 0.1), -1.0);   // на границе u = eps
    EXPECT_DOUBLE_EQ(RelayModel27::relay(-0.1, 1.0, 0.1), 1.0);   // на границе u = -eps
}

TEST(RelayModel27Test, NextStepAddsRelayTerm) {
    const RelayModel27 model(0.8, 0.5, 0.1);
    EXPECT_TRUE(near(model.nextStep(2.0, 0.0, 1.0, 0.1), 0.8 * 2.0 + 0.5));
    EXPECT_TRUE(near(model.nextStep(2.0, 0.0, -1.0, 0.1), 0.8 * 2.0 - 0.5));
}

TEST(RelayModel27Test, RejectsNegativeEpsilon) {
    EXPECT_THROW(RelayModel27(0.8, 0.5, -0.01), std::invalid_argument);
}

// ---------------------------- Model 3.1 ----------------------------

TEST(DecayModel31Test, IdAndTitle) {
    DecayModel31 model;
    EXPECT_EQ(model.id(), "3.1");
    EXPECT_FALSE(model.title().empty());
}

TEST(DecayModel31Test, EulerStepMatchesFormula) {
    const DecayModel31 model(1.0, 1.0);
    // y + 0.1*(-1*y + 1*u) = y + 0.1*(u - y)
    EXPECT_TRUE(near(model.nextStep(10.0, 0.0, 20.0, 0.1), 11.0));
}

TEST(DecayModel31Test, WithoutInputDecaysExponentially) {
    const DecayModel31 model(1.0, 0.0);
    double y = 1.0;
    for (int i = 0; i < 10; ++i) {
        y = model.nextStep(y, 0.0, 0.0, 0.1);
    }
    EXPECT_TRUE(near(y, std::pow(0.9, 10), 1e-12));
}

TEST(DecayModel31Test, RejectsInvalidParameters) {
    EXPECT_THROW(DecayModel31(0.0, 1.0), std::invalid_argument);
    EXPECT_THROW(DecayModel31(-1.0, 1.0), std::invalid_argument);
    const DecayModel31 model(1.0, 1.0);
    EXPECT_THROW(model.nextStep(1.0, 0.0, 1.0, 0.0), std::invalid_argument);
}
