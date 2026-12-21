// Тесты симулятора: режимы А и Б, таблица, CSV.
#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Model.h"
#include "PidController.h"
#include "Simulation.h"
#include "test_utils.hpp"

using namespace tmau::as06801;
using test_utils::near;

namespace {

// Заглушка модели для проверки вызовов симулятора.
class SpyModel final : public Model {
public:
    explicit SpyModel(double gain = 1.0, bool diverge = false) : gain_(gain), diverge_(diverge) {}

    double nextStep(double y, double previousY, double u, double dt) const override {
        (void)y;
        (void)previousY;
        (void)dt;
        ++calls_;
        lastInput_ = u;
        if (diverge_ && calls_ > 2) {
            return std::numeric_limits<double>::quiet_NaN();
        }
        return gain_ * u;
    }
    std::string id() const override { return "spy"; }
    std::string title() const override { return "Заглушка"; }

    mutable int calls_ = 0;
    mutable double lastInput_ = 0.0;

private:
    double gain_;
    bool diverge_;
};

}  // namespace

TEST(SimulationTest, ModeAReturnsInitialSampleAndRequestedSteps) {
    LinearModel13 model(0.5, 0.2, 0.5);
    PidController pid({1.0, 0.0, 0.0, 0.0, 100.0}, 0.1);
    SimulationConfig cfg = test_utils::modeA();
    cfg.steps = 7;
    const SimulationResult result = simulate(model, pid, cfg);
    ASSERT_EQ(result.samples.size(), 8U);
    EXPECT_EQ(result.samples.front().step, 0U);
    EXPECT_EQ(result.samples.back().step, 7U);
    EXPECT_EQ(result.reason, StopReason::Completed);
    EXPECT_FALSE(result.reachedTolerance);
    EXPECT_TRUE(near(result.samples.back().time, 0.7));
}

TEST(SimulationTest, StoresInitialOutputAndError) {
    LinearModel13 model(0.5, 0.2, 0.5);
    PidController pid({1.0, 0.0, 0.0, 0.0, 100.0}, 0.1);
    SimulationConfig cfg = test_utils::modeA();
    cfg.initialOutput = 12.0;
    cfg.setpoint = 30.0;
    const SimulationResult result = simulate(model, pid, cfg);
    ASSERT_FALSE(result.samples.empty());
    EXPECT_DOUBLE_EQ(result.samples.front().output, 12.0);
    EXPECT_DOUBLE_EQ(result.samples.front().error, 18.0);
    EXPECT_DOUBLE_EQ(result.samples.front().control, 0.0);
}

TEST(SimulationTest, EarlyZeroToleranceStopsAtInitialSample) {
    LinearModel13 model(0.5, 0.2, 0.5);
    PidController pid({1.0, 0.0, 0.0, 0.0, 100.0}, 0.1);
    SimulationConfig cfg = test_utils::modeB();
    cfg.initialOutput = 60.0;
    cfg.setpoint = 60.0;
    const SimulationResult result = simulate(model, pid, cfg);
    ASSERT_EQ(result.samples.size(), 1U);
    EXPECT_TRUE(result.reachedTolerance);
    EXPECT_EQ(result.reason, StopReason::ToleranceReached);
}

TEST(SimulationTest, ModeBStopsWhenToleranceIsReached) {
    DecayModel31 model(1.0, 1.0);
    PidController pid({2.0, 5.0, 0.05, 0.0, 100.0}, 0.1);
    SimulationConfig cfg = test_utils::modeB();
    cfg.tolerance = 0.1;
    const SimulationResult result = simulate(model, pid, cfg);
    EXPECT_EQ(result.reason, StopReason::ToleranceReached);
    EXPECT_TRUE(result.reachedTolerance);
    EXPECT_LE(std::abs(result.samples.back().error), cfg.tolerance);
    ASSERT_GE(result.samples.size(), 2U);
    EXPECT_GT(std::abs(result.samples[result.samples.size() - 2].error), cfg.tolerance);
}

TEST(SimulationTest, ModeBReportsStepLimitWhenToleranceIsUnreachable) {
    LinearModel13 model(0.5, 0.2, 0.5);
    PidController pid({0.1, 0.0, 0.0, 0.0, 100.0}, 0.1);
    SimulationConfig cfg = test_utils::modeB();
    cfg.tolerance = 0.001;
    cfg.maxSteps = 5;
    const SimulationResult result = simulate(model, pid, cfg);
    EXPECT_EQ(result.samples.size(), 6U);
    EXPECT_EQ(result.reason, StopReason::MaxStepsReached);
    EXPECT_FALSE(result.reachedTolerance);
}

TEST(SimulationTest, CallsModelOncePerStepAndPassesControl) {
    SpyModel model;
    // Чисто интегральный регулятор с dt = 1: u = sum(e * dt). После первого шага
    // выход SpyModel равен u, ошибка становится нулевой, u сохраняется равным 10.
    PidController pid({0.0, 1.0, 0.0, 0.0, 100.0}, 1.0);
    SimulationConfig cfg = test_utils::modeA();
    cfg.steps = 4;
    cfg.setpoint = 10.0;
    cfg.initialOutput = 0.0;
    cfg.dt = 1.0;
    simulate(model, pid, cfg);
    EXPECT_EQ(model.calls_, 4);
    EXPECT_DOUBLE_EQ(model.lastInput_, 10.0);
}

TEST(SimulationTest, StopsOnNonFiniteModelOutput) {
    SpyModel model(1.0, true);
    PidController pid({1.0, 0.0, 0.0, 0.0, 100.0}, 0.1);
    SimulationConfig cfg = test_utils::modeA();
    cfg.steps = 10;
    const SimulationResult result = simulate(model, pid, cfg);
    EXPECT_EQ(result.reason, StopReason::Diverged);
    EXPECT_EQ(result.samples.size(), 3U);
    EXPECT_LT(result.samples.size(), cfg.steps + 1);
}

TEST(SimulationTest, RejectsInvalidConfiguration) {
    LinearModel13 model(0.5, 0.2, 0.5);
    PidController pid({1.0, 0.0, 0.0, 0.0, 100.0}, 0.1);
    SimulationConfig cfg = test_utils::modeA();
    cfg.dt = 0.0;
    EXPECT_THROW(simulate(model, pid, cfg), std::invalid_argument);

    cfg = test_utils::modeB();
    cfg.tolerance = -1.0;
    EXPECT_THROW(simulate(model, pid, cfg), std::invalid_argument);

    cfg = test_utils::modeB();
    cfg.maxSteps = 0;
    EXPECT_THROW(simulate(model, pid, cfg), std::invalid_argument);
}

TEST(SimulationTest, LabelsAreNotEmpty) {
    EXPECT_FALSE(modeLabel(SimulationMode::FixedSteps).empty());
    EXPECT_FALSE(modeLabel(SimulationMode::UntilError).empty());
    EXPECT_FALSE(stopReasonLabel(StopReason::Completed).empty());
    EXPECT_FALSE(stopReasonLabel(StopReason::ToleranceReached).empty());
    EXPECT_FALSE(stopReasonLabel(StopReason::MaxStepsReached).empty());
    EXPECT_FALSE(stopReasonLabel(StopReason::Diverged).empty());
}

TEST(SimulationTest, PrintTableContainsHeaderAndRows) {
    LinearModel13 model(0.5, 0.2, 0.5);
    PidController pid({1.0, 0.0, 0.0, 0.0, 100.0}, 0.1);
    SimulationConfig cfg = test_utils::modeA();
    cfg.steps = 2;
    const SimulationResult result = simulate(model, pid, cfg);
    std::ostringstream out;
    printTable(result.samples, out);
    const std::string text = out.str();
    EXPECT_NE(text.find("step"), std::string::npos);
    EXPECT_NE(text.find("setpoint"), std::string::npos);
    EXPECT_NE(text.find("control"), std::string::npos);
    EXPECT_NE(text.find("|    2 |"), std::string::npos);
}

TEST(SimulationTest, SaveCsvWritesHeaderAndValues) {
    const std::string path = "pid_test_results.csv";
    const std::vector<Sample> samples = {
        {0, 0.0, 60.0, 20.0, 40.0, 0.0},
        {1, 0.1, 60.0, 31.0, 29.0, 55.0},
    };
    ASSERT_TRUE(saveCsv(samples, path));

    std::ifstream file(path);
    ASSERT_TRUE(file.good());
    std::string header;
    std::getline(file, header);
    EXPECT_EQ(header, "step,time,setpoint,output,error,control");
    std::string row;
    std::getline(file, row);
    EXPECT_EQ(row.substr(0, row.find(',')), "0");

    file.close();
    std::remove(path.c_str());

    EXPECT_FALSE(saveCsv(samples, "no_such_directory/file.csv"));
}
