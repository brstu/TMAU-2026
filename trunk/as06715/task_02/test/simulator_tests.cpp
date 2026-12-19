#include "simulator.h"

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>
#include <tuple>

// ================== Параметризованный тест ==================
class SimulatorParameterizedTest
    : public ::testing::TestWithParam<std::tuple<double, double, int, double>> {
protected:
    Simulator simulator;
};

TEST_P(SimulatorParameterizedTest, DelayModelConvergence) {
    const auto [a, b, delay, initial] = GetParam();
    const DelayModel model(a, b, delay);
    const StepSignal signal(1.0);
    const int steps = 20;

    const SimulationResult result = simulator.run(model, signal, steps, initial);

    ASSERT_EQ(result.input.size(), static_cast<std::size_t>(steps));
    ASSERT_EQ(result.output.size(), static_cast<std::size_t>(steps + 1));
    EXPECT_DOUBLE_EQ(result.output[0], initial);

    for (double v : result.output)
        EXPECT_TRUE(std::isfinite(v));

    // Для устойчивых конфигураций (|a| < 0.95) выход ограничен
    if (std::abs(a) < 0.95) {
        for (double v : result.output)
            EXPECT_LT(std::abs(v), 1e6);
    }
}

INSTANTIATE_TEST_SUITE_P(
    DelayModelVariants,
    SimulatorParameterizedTest,
    ::testing::Values(
        std::make_tuple(0.5, 1.0, 1, 0.0),
        std::make_tuple(0.8, 0.5, 2, 1.0),
        std::make_tuple(-0.5, 1.0, 1, 0.0),
        std::make_tuple(0.0, 1.0, 3, 0.5),
        std::make_tuple(0.9, 0.1, 1, 2.0)
    )
);

// ================== Обычные тесты ==================
TEST(SimulatorTest, ZeroInputZeroInitialStaysAtRest) {
    const DelayModel model(0.8, 0.5, 1);
    const StepSignal signal(0.0);
    const Simulator simulator;
    const auto result = simulator.run(model, signal, 10, 0.0);
    for (double v : result.output)
        EXPECT_DOUBLE_EQ(v, 0.0);
}

TEST(SimulatorTest, DifferentialModelMatchesAnalytical) {
    // dy/dt = b·sin(π/2) = 1.0 → y(t) = y0 + t
    const DifferentialModel model(1.0, 0.1);
    const StepSignal signal(M_PI / 2.0);
    const Simulator simulator;
    const int steps = 10;
    const auto result = simulator.run(model, signal, steps, 0.0);

    for (int i = 0; i <= steps; ++i)
        EXPECT_NEAR(result.output[static_cast<std::size_t>(i)], i * 0.1, 1e-9);
}

TEST(SimulatorTest, InvalidStepsThrows) {
    const DelayModel model(0.8, 0.5, 1);
    const StepSignal signal(1.0);
    const Simulator simulator;
    EXPECT_THROW(simulator.run(model, signal, 0, 0.0), std::invalid_argument);
    EXPECT_THROW(simulator.run(model, signal, -5, 0.0), std::invalid_argument);
}

TEST(SimulatorTest, NonFiniteInitialThrows) {
    const DelayModel model(0.8, 0.5, 1);
    const StepSignal signal(1.0);
    const Simulator simulator;
    EXPECT_THROW(simulator.run(model, signal, 5, std::nan("")), std::invalid_argument);
    EXPECT_THROW(
        simulator.run(model, signal, 5, std::numeric_limits<double>::infinity()),
        std::invalid_argument);
}

TEST(SimulatorTest, SavesResultsToCsv) {
    const auto path = std::filesystem::temp_directory_path() / "variant21_sim_test.csv";
    const DelayModel model(0.8, 0.5, 1);
    const StepSignal signal(1.0);
    const Simulator simulator;
    const auto result = simulator.run(model, signal, 2, 0.0);
    ASSERT_NO_THROW(simulator.saveCsv(path, model, signal, result));

    std::ifstream file(path);
    ASSERT_TRUE(file.is_open());
    const std::string content((std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());
    file.close();
    std::error_code ec;
    std::filesystem::remove(path, ec);

    EXPECT_NE(content.find("tau,u,y,model_code,model_name,signal_name"), std::string::npos);
    EXPECT_NE(content.find("Model 1.2"), std::string::npos);
    EXPECT_NE(content.find("Ступенчатое"), std::string::npos);
}