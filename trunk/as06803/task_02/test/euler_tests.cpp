#include "Simulation.h"

#include <gtest/gtest.h>

#include <cmath>

namespace {
struct EulerCase {
    const char* label;
    int steps;
    double dt;
};
class EulerStepTest : public testing::TestWithParam<EulerCase> {};
}

TEST_P(EulerStepTest, ConstantInputEulerSolutionMatchesAnalyticalValue) {
    const EulerCase& testCase = GetParam();
    constexpr double b = 0.5;
    constexpr double amplitude = 2.0;
    constexpr double initial = 1.25;
    constexpr double totalTime = 1.0;

    const DifferentialModel32 model(b);
    const auto points = runSimulation(model, InputSignal::Step, testCase.steps,
                                      initial, amplitude, testCase.dt);
    const double analytical = initial + b * amplitude * totalTime;

    ASSERT_EQ(points.size(), static_cast<std::size_t>(testCase.steps + 1));
    EXPECT_NEAR(points.back().output, analytical, 1e-12);
}

INSTANTIATE_TEST_SUITE_P(
    EulerStepSizes,
    EulerStepTest,
    testing::Values(
        EulerCase{"DT_020", 5, 0.2},
        EulerCase{"DT_010", 10, 0.1},
        EulerCase{"DT_005", 20, 0.05}
    ),
    [](const testing::TestParamInfo<EulerCase>& info) {
        return info.param.label;
    }
);
