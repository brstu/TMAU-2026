#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "LinearModel.h"
#include "PureLinearDecayModel.h"
#include "SquareRootModel.h"
#include "StabilityAnalyzer.h"

TEST(LinearModelTest, HandCalculatedStepResponse)
{
    LinearModel model(0.5, 1.0, 0.0, 0.0);
    const std::vector<double> y = model.calculate({1.0, 1.0, 1.0});

    ASSERT_EQ(y.size(), 3u);
    EXPECT_DOUBLE_EQ(y[0], 1.0);
    EXPECT_DOUBLE_EQ(y[1], 1.5);
    EXPECT_DOUBLE_EQ(y[2], 1.75);
}

TEST(LinearModelTest, UsesDelayedInputs)
{
    LinearModel model(0.5, 0.0, 1.0, 2.0);
    const std::vector<double> y = model.calculate({1.0, 1.0, 1.0});

    ASSERT_EQ(y.size(), 3u);
    EXPECT_DOUBLE_EQ(y[0], 0.0);
    EXPECT_DOUBLE_EQ(y[1], 1.0);
    EXPECT_DOUBLE_EQ(y[2], 3.5);
}

TEST(LinearModelTest, ZeroInputKeepsZeroState)
{
    LinearModel model(0.9, 2.0, 1.0, 0.5);
    const std::vector<double> y = model.calculate({0.0, 0.0, 0.0, 0.0});

    for (double value : y)
        EXPECT_DOUBLE_EQ(value, 0.0);
}

TEST(LinearModelTest, EmptyInputReturnsEmptyOutput)
{
    LinearModel model(0.5, 1.0, 1.0, 1.0);
    EXPECT_TRUE(model.calculate({}).empty());
}

TEST(LinearModelTest, CharacteristicRootEqualsA)
{
    LinearModel model(0.75, 1.0, 2.0, 3.0);
    const auto roots = model.characteristicRoots();

    ASSERT_EQ(roots.size(), 1u);
    EXPECT_DOUBLE_EQ(roots[0].real(), 0.75);
    EXPECT_DOUBLE_EQ(roots[0].imag(), 0.0);
}

TEST(LinearModelTest, StabilityBoundaryValues)
{
    EXPECT_EQ(analyzeRoots(LinearModel(0.999, 1, 1, 1).characteristicRoots()).status,
              StabilityStatus::Stable);
    EXPECT_EQ(analyzeRoots(LinearModel(1.0, 1, 1, 1).characteristicRoots()).status,
              StabilityStatus::Marginal);
    EXPECT_EQ(analyzeRoots(LinearModel(1.001, 1, 1, 1).characteristicRoots()).status,
              StabilityStatus::Unstable);
}

TEST(SquareRootModelTest, HandCalculatedValues)
{
    SquareRootModel model(0.0, 2.0);
    const std::vector<double> y = model.calculate({4.0, -9.0, 0.0});

    ASSERT_EQ(y.size(), 3u);
    EXPECT_DOUBLE_EQ(y[0], 4.0);
    EXPECT_DOUBLE_EQ(y[1], -6.0);
    EXPECT_DOUBLE_EQ(y[2], 0.0);
}

TEST(SquareRootModelTest, RecurrenceUsesPreviousOutput)
{
    SquareRootModel model(0.5, 1.0);
    const std::vector<double> y = model.calculate({1.0, 1.0, 1.0});

    ASSERT_EQ(y.size(), 3u);
    EXPECT_DOUBLE_EQ(y[0], 1.0);
    EXPECT_DOUBLE_EQ(y[1], 1.5);
    EXPECT_DOUBLE_EQ(y[2], 1.75);
}

TEST(SquareRootModelTest, ZeroInputGivesZeroOutput)
{
    SquareRootModel model(0.7, 3.0);
    for (double value : model.calculate({0.0, 0.0, 0.0}))
        EXPECT_DOUBLE_EQ(value, 0.0);
}

TEST(PureLinearDecayModelTest, MatchesAnalyticalSolution)
{
    const double a = 0.5;
    const double h = 0.1;
    const double y0 = 10.0;

    PureLinearDecayModel model(a, h, y0);
    const std::vector<double> y = model.calculate(std::vector<double>(6, 0.0));

    ASSERT_EQ(y.size(), 6u);
    for (std::size_t k = 0; k < y.size(); ++k)
    {
        const double expected = y0 * std::pow(1.0 - a * h, static_cast<double>(k));
        EXPECT_NEAR(y[k], expected, 1e-12) << "step " << k;
    }
}

TEST(PureLinearDecayModelTest, SingleEulerStep)
{
    PureLinearDecayModel model(2.0, 0.1, 5.0);
    const std::vector<double> y = model.calculate({0.0, 0.0});

    ASSERT_EQ(y.size(), 2u);
    EXPECT_DOUBLE_EQ(y[0], 5.0);
    EXPECT_NEAR(y[1], 4.0, 1e-12);
}

TEST(PureLinearDecayModelTest, ZeroInitialStateStaysZero)
{
    PureLinearDecayModel model(0.5, 0.1, 0.0);
    for (double value : model.calculate(std::vector<double>(5, 0.0)))
        EXPECT_DOUBLE_EQ(value, 0.0);
}

TEST(PureLinearDecayModelTest, EmptyInputReturnsEmptyOutput)
{
    PureLinearDecayModel model(0.5);
    EXPECT_TRUE(model.calculate({}).empty());
}
