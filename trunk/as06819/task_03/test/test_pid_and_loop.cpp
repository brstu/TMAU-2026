#include "loop_simulator.hpp"
#include "pid_regulator.hpp"
#include "plant_models.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <string>

namespace lab03 {
namespace {

TEST(PidRegulatorSuite, ProportionalOnlyRespondsToErrorDelta) {
    IncrementalPid pid({2.0, 0.0, 0.0, -50.0, 50.0});
    // Шаг 0: e0 = 10 -> u0 = 0 + 2*(10 - 0) = 20
    EXPECT_DOUBLE_EQ(pid.compute(30.0, 20.0, 0.5), 20.0);
    // Шаг 1: y вырос до 25 -> e1 = 5 -> du = 2*(5 - 10) = -10 -> u1 = 10
    EXPECT_DOUBLE_EQ(pid.compute(30.0, 25.0, 0.5), 10.0);
    EXPECT_DOUBLE_EQ(pid.lastControl(), 10.0);
}

TEST(PidRegulatorSuite, IntegralAndDerivativeComponentsWorkProperly) {
    IncrementalPid pid({1.0, 0.5, 0.2, -100.0, 100.0});
    // Шаг 0: e0 = 10, dt = 0.5 -> P=10, I=0.5*10*0.5=2.5, D=(0.2/0.5)*10=4.0 -> u0 = 16.5
    EXPECT_NEAR(pid.compute(10.0, 0.0, 0.5), 16.5, 1e-12);
    // Шаг 1: e1 = 10, dt = 0.5 -> P=0, I=2.5, D=(0.2/0.5)*(10 - 20 + 0) = -4.0 -> u1 = 15.0
    EXPECT_NEAR(pid.compute(10.0, 0.0, 0.5), 15.0, 1e-12);

    pid.reset();
    EXPECT_DOUBLE_EQ(pid.lastControl(), 0.0);
}

TEST(PidRegulatorSuite, EnforcesActuatorClampingAntiWindup) {
    IncrementalPid pid({10.0, 5.0, 0.0, -15.0, 25.0});
    EXPECT_DOUBLE_EQ(pid.compute(100.0, 0.0, 1.0), 25.0);
    EXPECT_DOUBLE_EQ(pid.compute(-100.0, 0.0, 1.0), -15.0);
}

TEST(PidRegulatorSuite, RejectsInvalidGainsAndInputs) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(IncrementalPid({nanVal, 0.0, 0.0, -10.0, 10.0}), RegulatorConfigError);
    EXPECT_THROW(IncrementalPid({1.0, 0.0, 0.0, 10.0, 10.0}), RegulatorConfigError);
    EXPECT_THROW(IncrementalPid({1.0, 0.0, 0.0, 20.0, -5.0}), RegulatorConfigError);

    IncrementalPid pid({1.0, 0.1, 0.0, -10.0, 10.0});
    EXPECT_THROW(pid.compute(nanVal, 0.0, 0.1), RegulatorConfigError);
    EXPECT_THROW(pid.compute(1.0, 0.0, 0.0), RegulatorConfigError);
}

TEST(ClosedLoopSimulatorSuite, ModeARunsExactNumberOfStepsAndConverges) {
    DifferentialQuadraticPlant38 plant(0.15, 0.002, 0.8, 20.0);
    IncrementalPid pid({1.5, 0.45, 0.25, 0.0, 100.0});
    ClosedLoopSimulator sim(plant, pid);

    SimulationConfig cfg;
    cfg.mode = SimulationMode::FixedSteps;
    cfg.setpoint = 60.0;
    cfg.initialOutput = 20.0;
    cfg.timeStep = 0.5;
    cfg.maxSteps = 80;

    const auto trace = sim.run(cfg);
    ASSERT_EQ(trace.size(), 81u);
    EXPECT_EQ(trace.front().step, 0);
    EXPECT_DOUBLE_EQ(trace.front().output, 20.0);
    EXPECT_NEAR(trace.back().output, 60.0, 0.1);
}

TEST(ClosedLoopSimulatorSuite, ModeBStopsEarlyWhenToleranceReached) {
    LinearDelayPlant110 plant(0.85, 0.12, 0.05, 15.0);
    IncrementalPid pid({1.1, 0.3, 0.15, -100.0, 100.0});
    ClosedLoopSimulator sim(plant, pid);

    SimulationConfig cfg;
    cfg.mode = SimulationMode::SteadyTolerance;
    cfg.setpoint = 50.0;
    cfg.initialOutput = 15.0;
    cfg.timeStep = 1.0;
    cfg.maxSteps = 500;
    cfg.tolerance = 0.05;
    cfg.steadyHoldSteps = 3;

    const auto trace = sim.run(cfg);
    EXPECT_LT(trace.size(), 501u);
    EXPECT_LE(std::abs(trace.back().error), 0.05);
}

TEST(ClosedLoopSimulatorSuite, ExportsCsvAndValidatesBadConfig) {
    NonlinearCosLogPlant24 plant(0.4, 5.0, 0.0);
    IncrementalPid pid({1.0, 0.2, 0.0, -50.0, 50.0});
    ClosedLoopSimulator sim(plant, pid);

    SimulationConfig badCfg;
    badCfg.maxSteps = 0;
    EXPECT_THROW(sim.run(badCfg), PlantDomainError);

    SimulationConfig okCfg;
    okCfg.maxSteps = 5;
    const auto trace = sim.run(okCfg);

    const std::string tmpCsv = "test_pid_export.csv";
    ClosedLoopSimulator::exportToCsv(tmpCsv, trace);

    std::ifstream in(tmpCsv);
    ASSERT_TRUE(in.is_open());
    std::string header;
    std::getline(in, header);
    EXPECT_EQ(header, "tau,t,w,y,e,u");
    in.close();
    std::remove(tmpCsv.c_str());
}

} // namespace
} // namespace lab03
