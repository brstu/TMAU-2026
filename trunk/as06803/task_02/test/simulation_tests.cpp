#include "Simulation.h"

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {
struct SignalCase {
    const char* name;
    InputSignal signal;
    double amplitude;
    std::vector<double> expected;
};

class SimulationSignalTest : public testing::TestWithParam<SignalCase> {};
}

TEST_P(SimulationSignalTest, ProducesExpectedLinearModelSequence) {
    const SignalCase& testCase = GetParam();
    const LinearModel18 model(0.5, 0.2, 0.3, 0.1);
    const auto points = runSimulation(model, testCase.signal, 3, 0.0,
                                      testCase.amplitude, 1.0);
    ASSERT_EQ(points.size(), testCase.expected.size());
    for (std::size_t i = 0; i < points.size(); ++i) {
        EXPECT_NEAR(points[i].output, testCase.expected[i], 1e-12)
            << "Сценарий: " << testCase.name << ", шаг: " << i;
    }
}

INSTANTIATE_TEST_SUITE_P(
    InputModes,
    SimulationSignalTest,
    testing::Values(
        SignalCase{"Step", InputSignal::Step, 1.0, {0.0, 0.3, 0.55, 0.735}},
        SignalCase{"Impulse", InputSignal::Impulse, 1.0, {0.0, 0.3, 0.25, 0.185}},
        SignalCase{"Harmonic", InputSignal::Harmonic, 1.0,
                   {0.0, 0.0, 0.3 * std::sin(1.0),
                    0.5 * 0.3 * std::sin(1.0) + 0.3 * std::sin(2.0)
                        + 0.1 * std::sin(1.0)}}
    ),
    [](const testing::TestParamInfo<SignalCase>& info) {
        return info.param.name;
    }
);

TEST(SimulationTest, ZeroStepsReturnsOnlyInitialPoint) {
    const DifferentialModel32 model(0.5);
    const auto points = runSimulation(model, InputSignal::Step, 0, 2.0, 1.0, 0.1);
    ASSERT_EQ(points.size(), 1U);
    EXPECT_EQ(points[0].tau, 0);
    EXPECT_DOUBLE_EQ(points[0].output, 2.0);
}

TEST(SimulationTest, DifferentialModelUsesEulerStep) {
    const DifferentialModel32 model(0.5);
    const auto points = runSimulation(model, InputSignal::Step, 4, 0.0, 2.0, 0.1);
    ASSERT_EQ(points.size(), 5U);
    EXPECT_DOUBLE_EQ(points.back().output, 0.4);
}

TEST(SimulationTest, SavesResultsToCsv) {
    const auto path = std::filesystem::temp_directory_path() / "variant8_task02_results.csv";
    const std::vector<SimulationPoint> points{{0, 1.0, 0.0}, {1, 1.0, 0.3}};
    ASSERT_TRUE(saveCsv(points, "Model 1.8", "Step", path.string()));

    std::ifstream file(path, std::ios::binary);
    ASSERT_TRUE(file.is_open());
    const std::string content((std::istreambuf_iterator<char>(file)),
                              std::istreambuf_iterator<char>());
    file.close();
    std::error_code error;
    std::filesystem::remove(path, error);

    EXPECT_NE(content.find("model,signal,tau,u_tau,y_tau"), std::string::npos);
    EXPECT_NE(content.find("Model 1.8"), std::string::npos);
    EXPECT_NE(content.find("0,1,0"), std::string::npos);
}

TEST(SimulationTest, ReturnsFalseForInvalidCsvPath) {
    const auto path = std::filesystem::temp_directory_path()
        / "variant8_missing_folder_for_csv" / "data.csv";
    EXPECT_FALSE(saveCsv({}, "Model 1.8", "Step", path.string()));
}
