#include <gtest/gtest.h>

#include "LinearModel17.h"

#include <cmath>
#include <tuple>
#include <vector>

class LinearStepTest : public ::testing::TestWithParam<std::tuple<double, double, double>> {};

TEST_P(LinearStepTest, ProducesExpectedFirstStep) {
    const auto [a, input, expected] = GetParam();
    LinearModel17 model(a, 2.0, 0.0, 0.0);
    EXPECT_NEAR(model.step(input, 1.0), expected, 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    MultipleInputSets,
    LinearStepTest,
    ::testing::Values(
        std::make_tuple(0.0, 1.0, 2.0),
        std::make_tuple(0.5, 2.0, 4.0),
        std::make_tuple(-0.5, 3.0, 6.0),
        std::make_tuple(0.9, -1.5, -3.0),
        std::make_tuple(-0.9, 0.25, 0.5)
    )
);
