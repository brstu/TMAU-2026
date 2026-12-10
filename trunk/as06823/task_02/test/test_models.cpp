#include "ObjectModel.h"

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <stdexcept>

namespace {

const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kInfinity = std::numeric_limits<double>::infinity();
const double kMax = std::numeric_limits<double>::max();

} // namespace

// ============================================================
// Model 1.6
// ============================================================

TEST(Model16Test, CalculatesKnownValues) {
    Model16 model(0.4, 0.2, 0.1, 0.5);

    EXPECT_NEAR(model.advance(1.0, 0.1), 0.5, 1e-12);
    EXPECT_NEAR(model.advance(1.0, 0.1), 0.7, 1e-12);
    EXPECT_NEAR(model.advance(1.0, 0.1), 0.88, 1e-12);
}

TEST(Model16Test, ReturnsCorrectName) {
    Model16 model(0.4, 0.2, 0.1, 0.5);

    EXPECT_EQ(model.name(), "Model 1.6");
}

TEST(Model16Test, RejectsNonFiniteA1) {
    EXPECT_THROW(
        Model16(kNaN, 0.0, 0.0, 0.0),
        std::invalid_argument
    );
}

TEST(Model16Test, RejectsNonFiniteA2) {
    EXPECT_THROW(
        Model16(0.0, kNaN, 0.0, 0.0),
        std::invalid_argument
    );
}

TEST(Model16Test, RejectsNonFiniteA3) {
    EXPECT_THROW(
        Model16(0.0, 0.0, kNaN, 0.0),
        std::invalid_argument
    );
}

TEST(Model16Test, RejectsNonFiniteB) {
    EXPECT_THROW(
        Model16(0.0, 0.0, 0.0, kInfinity),
        std::invalid_argument
    );
}

// ============================================================
// Model 2.8
// ============================================================

TEST(Model28Test, CalculatesKnownValues) {
    Model28 model(2.5, 0.05, 0.01);

    EXPECT_NEAR(model.advance(1.0, 0.1), 0.05, 1e-12);
    EXPECT_NEAR(model.advance(1.0, 0.1), 0.16875, 1e-12);
}

TEST(Model28Test, ZeroInputAndZeroInitialStateRemainAtRest) {
    Model28 model(2.5, 0.05, 0.01);

    for (int i = 0; i < 20; ++i) {
        EXPECT_DOUBLE_EQ(model.advance(0.0, 0.1), 0.0);
    }
}

TEST(Model28Test, ReturnsCorrectName) {
    Model28 model(2.5, 0.05, 0.01);

    EXPECT_EQ(model.name(), "Model 2.8");
}

TEST(Model28Test, RejectsNonFiniteA) {
    EXPECT_THROW(
        Model28(kNaN, 0.0, 0.0),
        std::invalid_argument
    );
}

TEST(Model28Test, RejectsNonFiniteB) {
    EXPECT_THROW(
        Model28(0.0, kInfinity, 0.0),
        std::invalid_argument
    );
}

TEST(Model28Test, RejectsNonFiniteC) {
    EXPECT_THROW(
        Model28(0.0, 0.0, kNaN),
        std::invalid_argument
    );
}

// ============================================================
// Model 3.10
// ============================================================

TEST(Model310Test, EulerMethodCalculatesKnownValues) {
    Model310 model(1.0, 0.2);

    EXPECT_NEAR(model.advance(1.0, 0.1), 0.12, 1e-12);
    EXPECT_NEAR(model.advance(1.0, 0.1), 0.228, 1e-12);
    EXPECT_NEAR(model.advance(1.0, 0.1), 0.3252, 1e-12);
}

TEST(Model310Test, ReturnsCorrectName) {
    Model310 model(1.0, 0.2);

    EXPECT_EQ(model.name(), "Model 3.10");
}

TEST(Model310Test, RejectsNonFiniteA) {
    EXPECT_THROW(
        Model310(kNaN, 0.0),
        std::invalid_argument
    );
}

TEST(Model310Test, RejectsNonFiniteB) {
    EXPECT_THROW(
        Model310(0.0, kInfinity),
        std::invalid_argument
    );
}

// ============================================================
// Common Model validation
// ============================================================

TEST(ModelTest, RejectsNonFiniteInput) {
    Model310 model(1.0, 0.2);

    const std::array<double, 3> invalidInputs = {
        kNaN,
        kInfinity,
        -kInfinity
    };

    for (double input : invalidInputs) {
        EXPECT_THROW(
            model.advance(input, 0.1),
            ModelCalculationError
        );

        EXPECT_DOUBLE_EQ(model.value(), 0.0);
    }
}

TEST(ModelTest, RejectsNonFiniteTimeStep) {
    Model310 model(1.0, 0.2);

    const std::array<double, 5> invalidSteps = {
        kNaN,
        kInfinity,
        -kInfinity,
        0.0,
        -0.1
    };

    for (double dt : invalidSteps) {
        EXPECT_THROW(
            model.advance(1.0, dt),
            ModelCalculationError
        );
    }
}

TEST(ModelTest, RejectsNonPositiveTimeStep) {
    Model310 model(1.0, 0.2);

    EXPECT_THROW(
        model.advance(1.0, 0.0),
        ModelCalculationError
    );

    EXPECT_THROW(
        model.advance(1.0, -0.1),
        ModelCalculationError
    );
}

// ============================================================
// Non-finite calculation results
// ============================================================

TEST(ModelTest, RejectsNonFiniteCalculatedValue) {
    Model16 model(0.0, 0.0, 0.0, kMax);

    EXPECT_THROW(
        model.advance(2.0, 0.1),
        ModelCalculationError
    );
}

TEST(ModelTest, RejectsOverflowInModel28) {
    Model28 model(0.0, kMax, 0.0);

    EXPECT_THROW(
        model.advance(2.0, 0.1),
        ModelCalculationError
    );
}

TEST(ModelTest, RejectsOverflowInModel310) {
    Model310 model(0.0, kMax);

    EXPECT_THROW(
        model.advance(0.0, 2.0),
        ModelCalculationError
    );
}

// ============================================================
// State and reset
// ============================================================

TEST(ModelInvariantTest, ZeroStateRemainsAtRest) {
    Model16 linear(0.4, 0.2, 0.1, 0.0);
    Model28 nonlinear(2.5, 0.0, 0.0);
    Model310 differential(1.0, 0.0);

    for (int step = 0; step < 10; ++step) {
        EXPECT_DOUBLE_EQ(linear.advance(0.0, 0.1), 0.0);
        EXPECT_DOUBLE_EQ(nonlinear.advance(0.0, 0.1), 0.0);
        EXPECT_DOUBLE_EQ(differential.advance(0.0, 0.1), 0.0);
    }
}

TEST(ModelTest, InitialValueIsZero) {
    Model16 model(0.4, 0.2, 0.1, 0.5);

    EXPECT_DOUBLE_EQ(model.value(), 0.0);
}

TEST(ModelTest, ResetClearsCurrentAndPreviousStates) {
    Model16 model(1.0, 1.0, 1.0, 1.0);

    EXPECT_DOUBLE_EQ(model.advance(1.0, 0.1), 1.0);
    EXPECT_DOUBLE_EQ(model.advance(1.0, 0.1), 2.0);

    model.reset();

    EXPECT_DOUBLE_EQ(model.value(), 0.0);
    EXPECT_DOUBLE_EQ(model.advance(0.0, 0.1), 0.0);
}

TEST(ModelTest, FailedStepDoesNotChangeCurrentState) {
    Model16 model(0.0, 0.0, 0.0, 1.0);

    ASSERT_DOUBLE_EQ(model.advance(1.0, 0.1), 1.0);

    EXPECT_THROW(
        model.advance(kInfinity, 0.1),
        ModelCalculationError
    );

    EXPECT_DOUBLE_EQ(model.value(), 1.0);
}