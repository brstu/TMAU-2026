/**
 * @file suite_loop.cpp
 * @brief Интеграционные и параметризованные тесты замкнутой САУ и консольного меню (вариант 10).
 */

#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>
#include <vector>

#include "ControlLoopEngine.hpp"
#include "DiscretePid.hpp"
#include "TerminalMenu.hpp"
#include "ProcessModels.hpp"

using namespace tmau::as06811;

namespace {

struct ModeBCase {
    int plantId;
    double kp;
    double ki;
    double kd;
    double dt;
    double target;
    int maxExpectedSteps;
};

class LoopConvergenceParamTest : public ::testing::TestWithParam<ModeBCase> {};

TEST_P(LoopConvergenceParamTest, SettlesInsideToleranceBand) {
    const ModeBCase tc = GetParam();
    RegulatorConfig pidCfg{tc.kp, tc.ki, tc.kd, tc.dt, -250.0, 250.0, true};
    DiscretePid pid(pidCfg);

    LoopSettings loopCfg;
    loopCfg.criterion = StopCriterion::ByAccuracy;
    loopCfg.epsilon = 0.05;
    loopCfg.holdWindow = 3;
    loopCfg.safetyLimit = 300;
    loopCfg.targetLevel = tc.target;

    LoopTrace trace;
    if (tc.plantId == 1) {
        QuadraticEulerPlant34 plant(0.002, 0.2, tc.dt);
        trace = ControlLoopEngine::execute(plant, pid, loopCfg);
    } else if (tc.plantId == 2) {
        DiscretePlant110 plant(0.6, 1.0, 0.5);
        trace = ControlLoopEngine::execute(plant, pid, loopCfg);
    } else {
        ClampPlant22 plant(0.5, 2.0, -30.0, 30.0);
        trace = ControlLoopEngine::execute(plant, pid, loopCfg);
    }

    EXPECT_TRUE(trace.summary.settled);
    EXPECT_LE(static_cast<int>(trace.samples.size()), tc.maxExpectedSteps);
    EXPECT_LE(std::abs(trace.summary.residualError), 0.05);
}

INSTANTIATE_TEST_SUITE_P(
    ProcessModelsModeB,
    LoopConvergenceParamTest,
    ::testing::Values(
        ModeBCase{1, 13.0, 12.0, 0.9, 0.1, 50.0, 100},
        ModeBCase{1, 13.0, 12.0, 0.9, 0.1, 80.0, 80},
        ModeBCase{2, 0.24, 0.14, 0.04, 1.0, 50.0, 30},
        ModeBCase{3, 0.25, 0.22, 0.02, 1.0, 50.0, 25}
    )
);

TEST(ControlLoopEngineSuite, ExecutesMultiStepCascadeAndExportsCsv) {
    QuadraticEulerPlant34 plant(0.002, 0.2, 0.1);
    DiscretePid pid(RegulatorConfig{13.0, 12.0, 0.9, 0.1, -250.0, 250.0, true});

    LoopSettings settings;
    settings.criterion = StopCriterion::ByCount;
    settings.totalSteps = 90;

    std::vector<double> schedule(45, 25.0);
    schedule.insert(schedule.end(), 45, 65.0);

    const LoopTrace trace = ControlLoopEngine::executeSchedule(plant, pid, settings, schedule);
    ASSERT_EQ(trace.samples.size(), 90U);
    EXPECT_NEAR(trace.samples.back().plantOutput, 65.0, 0.6);

    std::ostringstream csvOut;
    ControlLoopEngine::exportCsvFile(csvOut, trace, plant.slug());
    const std::string csvText = csvOut.str();
    EXPECT_NE(csvText.find("# plant=Model_3_4"), std::string::npos);
    EXPECT_NE(csvText.find("step,time,setpoint,output,error,control,saturated"), std::string::npos);
}

TEST(ControlLoopEngineSuite, DetectsLoopDivergenceAndBadArgs) {
    DiscretePlant110 unstablePlant(1.6, 2.0, 1.0);
    DiscretePid pid(RegulatorConfig{5.0, 0.0, 0.0, 1.0, -500.0, 500.0, false});

    LoopSettings settings;
    settings.criterion = StopCriterion::ByCount;
    settings.totalSteps = 200;
    settings.targetLevel = 50.0;

    EXPECT_THROW(ControlLoopEngine::execute(unstablePlant, pid, settings), LoopDivergenceError);
    EXPECT_THROW(TerminalMenu::parseArgs({"--export-csv"}), std::invalid_argument);
    EXPECT_THROW(TerminalMenu::parseArgs({"--unknown"}), std::invalid_argument);
}

TEST(TerminalMenuSuite, RunsBatchAndInteractiveSessions) {
    std::istringstream dummyIn;
    std::ostringstream out;
    std::ostringstream err;

    const CliOptions batchOpts = TerminalMenu::parseArgs({"--batch"});
    EXPECT_EQ(TerminalMenu::runSession(dummyIn, out, err, batchOpts), 0);
    EXPECT_TRUE(err.str().empty());
    EXPECT_NE(out.str().find("Пакетный расчёт"), std::string::npos);

    // Модель 1.10 (a1=0.6, b1=1.0, b2=0.5), ПИД по Kp/Ki/Kd (Enter -> опт.), u_min/u_max (Enter), w=50, Режим А, 15 тактов
    std::istringstream interactiveIn("2\n0.6\n1.0\n0.5\n1\n\n\n\n\n\n50\n1\n15\n");
    std::ostringstream interactiveOut;
    std::ostringstream interactiveErr;
    EXPECT_EQ(TerminalMenu::runSession(interactiveIn, interactiveOut, interactiveErr, CliOptions{}), 0);
    EXPECT_TRUE(interactiveErr.str().empty());
    EXPECT_NE(interactiveOut.str().find("Модель 1.10"), std::string::npos);
}

} // namespace
