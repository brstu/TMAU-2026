#include "model.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>

// ---------- Model 1.2 ----------
TEST(DelayModelTest, KnownValueWithoutDelay) {
    // τ=0: y(1) = a·y(0) + b·u[-k] = 0.8·1 + 0.5·0 = 0.8
    const DelayModel model(0.8, 0.5, 2);
    std::vector<double> y{ 1.0 };
    std::vector<double> u{ 1.0 };
    EXPECT_DOUBLE_EQ(model.calculateNext(0, y, u), 0.8);
}

TEST(DelayModelTest, KnownValueWithDelay) {
    const DelayModel model(0.8, 0.5, 2);
    std::vector<double> y{ 1.0, 0.8, 0.64 };
    std::vector<double> u{ 1.0, 1.0, 1.0 };
    // τ=2: delayed = u[0] = 1.0 → y(3) = 0.8·0.64 + 0.5·1 = 1.012
    EXPECT_DOUBLE_EQ(model.calculateNext(2, y, u), 1.012);
}

TEST(DelayModelTest, ZeroInputZeroStateStaysAtRest) {
    const DelayModel model(0.8, 0.5, 1);
    std::vector<double> y{ 0.0, 0.0 };
    std::vector<double> u{ 0.0, 0.0 };
    EXPECT_DOUBLE_EQ(model.calculateNext(0, y, u), 0.0);
    EXPECT_DOUBLE_EQ(model.calculateNext(1, y, u), 0.0);
}

TEST(DelayModelTest, InvalidDelayThrows) {
    EXPECT_THROW(DelayModel(0.5, 0.5, 0), std::invalid_argument);
    EXPECT_THROW(DelayModel(0.5, 0.5, -1), std::invalid_argument);
}

TEST(DelayModelTest, Metadata) {
    const DelayModel model(0.8, 0.5, 2);
    EXPECT_EQ(model.number(), "Model 1.2");
    EXPECT_FALSE(model.name().empty());
    EXPECT_FALSE(model.formula().empty());
    EXPECT_DOUBLE_EQ(model.getA(), 0.8);
}

// ---------- Model 2.7 ----------
TEST(RelayModelTest, BelowMinusEpsilonReturnsMinusOne) {
    const RelayModel model(0.5, 1.0, 0.2);
    std::vector<double> y{ 0.0 };
    std::vector<double> u{ -0.5 };
    EXPECT_DOUBLE_EQ(model.calculateNext(0, y, u), -1.0);
}

TEST(RelayModelTest, AboveEpsilonReturnsPlusOne) {
    const RelayModel model(0.5, 1.0, 0.2);
    std::vector<double> y{ 0.0 };
    std::vector<double> u{ 0.5 };
    EXPECT_DOUBLE_EQ(model.calculateNext(0, y, u), 1.0);
}

TEST(RelayModelTest, DeadzoneBoundaryPositiveEpsilonZeroOutput) {
    // u = ε, y = 0 → u > ε? Нет. u >= -ε && y > 0? Нет. → relay = -1
    const RelayModel model(0.5, 1.0, 0.2);
    std::vector<double> y{ 0.0 };
    std::vector<double> u{ 0.2 };
    EXPECT_DOUBLE_EQ(model.calculateNext(0, y, u), -1.0);
}

TEST(RelayModelTest, DeadzonePositiveOutputKeepsSign) {
    // u ∈ (-ε, ε), y > 0 → relay = +1
    const RelayModel model(0.5, 1.0, 0.2);
    std::vector<double> y{ 0.5 };
    std::vector<double> u{ 0.1 };
    EXPECT_DOUBLE_EQ(model.calculateNext(0, y, u), 1.25);
}

TEST(RelayModelTest, DeadzoneNegativeOutputKeepsSign) {
    // u ∈ (-ε, ε), y < 0 → relay = -1
    const RelayModel model(0.5, 1.0, 0.2);
    std::vector<double> y{ -0.5 };
    std::vector<double> u{ 0.1 };
    EXPECT_DOUBLE_EQ(model.calculateNext(0, y, u), -1.25);
}

TEST(RelayModelTest, NegativeEpsilonThrows) {
    EXPECT_THROW(RelayModel(0.5, 1.0, -0.1), std::invalid_argument);
}

TEST(RelayModelTest, ZeroEpsilonAllowed) {
    EXPECT_NO_THROW(RelayModel(0.5, 1.0, 0.0));
}

TEST(RelayModelTest, Metadata) {
    const RelayModel model(0.5, 1.0, 0.2);
    EXPECT_EQ(model.number(), "Model 2.7");
    EXPECT_FALSE(model.name().empty());
    EXPECT_DOUBLE_EQ(model.getA(), 0.5);
}

// ---------- Model 3.5 ----------
TEST(DifferentialModelTest, EulerStepWithSinInput) {
    // u = π/2 → sin(π/2) = 1 → y(1) = 0 + 0.1·1·1 = 0.1
    const DifferentialModel model(1.0, 0.1);
    std::vector<double> y{ 0.0 };
    std::vector<double> u{ M_PI / 2.0 };
    EXPECT_NEAR(model.calculateNext(0, y, u), 0.1, 1e-12);
}

TEST(DifferentialModelTest, ZeroInputKeepsState) {
    const DifferentialModel model(1.0, 0.1);
    std::vector<double> y{ 2.0 };
    std::vector<double> u{ 0.0 };
    EXPECT_DOUBLE_EQ(model.calculateNext(0, y, u), 2.0);
}

TEST(DifferentialModelTest, InvalidDtThrows) {
    EXPECT_THROW(DifferentialModel(1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(DifferentialModel(1.0, -0.1), std::invalid_argument);
}

TEST(DifferentialModelTest, Metadata) {
    const DifferentialModel model(1.0, 0.1);
    EXPECT_EQ(model.number(), "Model 3.5");
    EXPECT_FALSE(model.name().empty());
    EXPECT_DOUBLE_EQ(model.getB(), 1.0);
    EXPECT_DOUBLE_EQ(model.getDt(), 0.1);
}