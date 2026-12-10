#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>

#include "ClosedLoopSimulator.h"
#include "LinearModel19.h"
#include "NonlinearModel21.h"
#include "ODEModel33.h"

TEST(ClosedLoopSimulatorTest, ModeARunsExactFixedStepsWithOde33) {
    ODEModel33 plant(1.0, 1.0, 0.1);
    PidGains gains{4.2, 6.5, 0.35, 0.1, -250.0, 250.0, true};
    PidController pid(gains);

    SimulationConfig cfg;
    cfg.mode = SimulationMode::FixedSteps;
    cfg.steps = 40;
    cfg.setpoint = 50.0;

    const SimulationResult result = ClosedLoopSimulator::run(plant, pid, cfg);
    ASSERT_EQ(result.points.size(), 40U);
    EXPECT_TRUE(result.metrics.converged);
    EXPECT_NEAR(result.points.back().output, 50.0, 0.01);
    EXPECT_NEAR(result.metrics.steadyStateError, 0.0, 0.01);
    EXPECT_LT(result.metrics.overshootPercent, 1.0);
}

TEST(ClosedLoopSimulatorTest, ModeBStopsWhenErrorRemainsBelowTolerance) {
    ODEModel33 plant(1.0, 1.0, 0.1);
    PidGains gains{4.2, 6.5, 0.35, 0.1, -250.0, 250.0, true};
    PidController pid(gains);

    SimulationConfig cfg;
    cfg.mode = SimulationMode::Tolerance;
    cfg.tolerance = 0.05;
    cfg.settleWindow = 3;
    cfg.maxSteps = 500;
    cfg.setpoint = 50.0;

    const SimulationResult result = ClosedLoopSimulator::run(plant, pid, cfg);
    EXPECT_TRUE(result.metrics.converged);
    EXPECT_LT(result.points.size(), 500U);
    EXPECT_LE(std::abs(result.points.back().error), 0.05);
}

TEST(ClosedLoopSimulatorTest, SupportsLinear19AndNonlinear21Plants) {
    LinearModel19 linPlant(0.5, 0.2, 0.1, 1.0);
    PidGains linGains{0.42, 0.22, 0.06, 1.0, -250.0, 250.0, true};
    PidController linPid(linGains);

    SimulationConfig linCfg;
    linCfg.mode = SimulationMode::Tolerance;
    linCfg.tolerance = 0.05;
    linCfg.maxSteps = 200;
    linCfg.setpoint = 50.0;

    const SimulationResult linResult = ClosedLoopSimulator::run(linPlant, linPid, linCfg);
    EXPECT_TRUE(linResult.metrics.converged);
    EXPECT_NEAR(linResult.points.back().output, 50.0, 0.05);

    NonlinearModel21 nonlinPlant(0.5, 0.002, 1.0, 0.2);
    PidGains nonlinGains{0.48, 0.35, 0.05, 1.0, -250.0, 250.0, true};
    PidController nonlinPid(nonlinGains);

    const SimulationResult nonlinResult = ClosedLoopSimulator::run(nonlinPlant, nonlinPid, linCfg);
    EXPECT_TRUE(nonlinResult.metrics.converged);
    EXPECT_NEAR(nonlinResult.points.back().output, 50.0, 0.05);
}

TEST(ClosedLoopSimulatorTest, RejectsInvalidConfigAndExportsCleanCsv) {
    ODEModel33 plant(1.0, 1.0, 0.1);
    PidGains gains{3.0, 4.0, 0.2, 0.1, -200.0, 200.0, true};
    PidController pid(gains);

    SimulationConfig badCfg;
    badCfg.mode = SimulationMode::FixedSteps;
    badCfg.steps = 0;
    EXPECT_THROW((void)ClosedLoopSimulator::run(plant, pid, badCfg), std::invalid_argument);

    SimulationConfig goodCfg;
    goodCfg.mode = SimulationMode::FixedSteps;
    goodCfg.steps = 5;
    goodCfg.setpoint = 25.0;

    const SimulationResult result = ClosedLoopSimulator::run(plant, pid, goodCfg);
    std::ostringstream csv;
    ClosedLoopSimulator::writeCsv(csv, result, "Model_3_3\nBAD");
    const std::string text = csv.str();
    EXPECT_NE(text.find("# model=Model_3_3BAD"), std::string::npos);
    EXPECT_NE(text.find("step,time,setpoint,output,error,control,saturated"), std::string::npos);
}
