#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <vector>

#include "impact.h"

TEST(InputSignalTest, StepSignalIsConstantOne)
{
    EXPECT_EQ(getInput(3, InputType::Step),
              (std::vector<double>{1.0, 1.0, 1.0}));
}

TEST(InputSignalTest, ImpulseOnlyFirstSample)
{
    EXPECT_EQ(getInput(3, InputType::Impulse),
              (std::vector<double>{1.0, 0.0, 0.0}));
}

TEST(InputSignalTest, HarmonicSignalUsesSine)
{
    const std::vector<double> u = getInput(3, InputType::Harmonic);

    ASSERT_EQ(u.size(), 3u);
    EXPECT_DOUBLE_EQ(u[0], std::sin(0.0));
    EXPECT_DOUBLE_EQ(u[1], std::sin(1.0));
    EXPECT_DOUBLE_EQ(u[2], std::sin(2.0));
}

TEST(InputSignalTest, NonPositiveStepsThrow)
{
    EXPECT_THROW(getInput(0, InputType::Step), std::invalid_argument);
    EXPECT_THROW(getInput(-5, InputType::Impulse), std::invalid_argument);
}
