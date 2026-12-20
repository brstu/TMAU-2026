#include <gtest/gtest.h>
#include "Application.h"
#include <sstream>

TEST(Simulation, FixedModeProducesNPlusOnePoints) {
    DiscreteIntegrator m; PIDController pid(defaultPID("1.4"));
    SimulationConfig c; c.maxSteps=10;
    auto r=runSimulation(m,pid,c);
    EXPECT_EQ(r.reason,StopReason::FixedSteps);
    ASSERT_EQ(r.points.size(),11u);
    EXPECT_DOUBLE_EQ(r.points.front().t,0.);
    EXPECT_DOUBLE_EQ(r.points.back().t,10.);
    EXPECT_EQ(r.points.back().k,10u);
}

TEST(Simulation, ErrorAndActuationAreAligned) {
    DiscreteIntegrator m; PIDController pid({0.5,0.,0.,-100.,100.});
    SimulationConfig c; c.setpoint=2.; c.maxSteps=2;
    auto r=runSimulation(m,pid,c);
    ASSERT_EQ(r.points.size(),3u);
    EXPECT_DOUBLE_EQ(r.points[0].e,2.);
    EXPECT_DOUBLE_EQ(r.points[1].u,1.);
    EXPECT_DOUBLE_EQ(r.points[1].y,1.);
    EXPECT_DOUBLE_EQ(r.points[1].e,1.);
    EXPECT_DOUBLE_EQ(r.points[2].u,0.5);
    EXPECT_NEAR(r.points[2].y,0.1,1e-12);
    EXPECT_NEAR(r.points[2].yOpen,1.2,1e-12);
}

TEST(Simulation, UntilToleranceRequiresConsecutiveSamples) {
    LogisticModel m; PIDController pid(defaultPID("2.8"));
    SimulationConfig c; c.mode=SimulationMode::UntilTolerance;
    c.setpoint=0.5; c.maxSteps=100; c.holdSteps=5; c.tolerance=0.02;
    auto r=runSimulation(m,pid,c);
    EXPECT_EQ(r.reason,StopReason::ToleranceReached);
    ASSERT_GE(r.points.size(),6u);
    for (std::size_t i=r.points.size()-5;i<r.points.size();++i)
        EXPECT_LE(std::abs(r.points[i].e),c.tolerance);
    EXPECT_LT(r.points.size(),101u);
}

TEST(Simulation, LinearUntilModeStopsAtSafetyLimit) {
    DiscreteIntegrator m; PIDController pid(defaultPID("1.4"));
    SimulationConfig c; c.mode=SimulationMode::UntilTolerance;
    c.setpoint=0.5; c.maxSteps=100;
    auto r=runSimulation(m,pid,c);
    EXPECT_EQ(r.reason,StopReason::StepLimit);
    EXPECT_EQ(r.points.size(),101u);
}

TEST(Simulation, DifferentialRespondsToControlAndTimeStep) {
    InputDriveModel m; PIDController pid({2.,0.,0.,-100.,100.});
    SimulationConfig c; c.setpoint=2.; c.maxSteps=10;
    const auto r=runSimulation(m,pid,c);
    EXPECT_DOUBLE_EQ(r.points[0].y,0.);
    EXPECT_NEAR(r.points.back().y,2.*(1.-std::pow(.9,10)),1e-12);
    EXPECT_NEAR(r.points.back().yOpen,1.,1e-12);
    EXPECT_NEAR(r.points.back().t,1.,1e-12);
}

TEST(Simulation, DifferentialReachesTolerance) {
    InputDriveModel m; PIDController pid(defaultPID("3.2"));
    SimulationConfig c; c.mode=SimulationMode::UntilTolerance;
    c.setpoint=3.; c.maxSteps=100;
    const auto r=runSimulation(m,pid,c);
    EXPECT_EQ(r.reason,StopReason::ToleranceReached);
    EXPECT_LE(std::abs(r.points.back().e),c.tolerance);
}

TEST(Simulation, LinearOutputVanishesAfterActuatorSaturates) {
    DiscreteIntegrator m; PIDController pid(defaultPID("1.4"));
    SimulationConfig c; c.setpoint=0.5; c.maxSteps=150;
    const auto r=runSimulation(m,pid,c);
    EXPECT_NEAR(r.points.back().u,10.,1e-9);
    EXPECT_NEAR(r.points.back().y,0.,1e-9);
    EXPECT_NEAR(r.points.back().e,0.5,1e-9);
}

TEST(Simulation, ResetsPlantAndControllerBetweenRuns) {
    LogisticModel m; PIDController pid(defaultPID("2.8"));
    SimulationConfig c; c.maxSteps=10;
    const auto a=runSimulation(m,pid,c), b=runSimulation(m,pid,c);
    ASSERT_EQ(a.points.size(),b.points.size());
    for (std::size_t i=0;i<a.points.size();++i) {
        EXPECT_DOUBLE_EQ(a.points[i].y,b.points[i].y);
        EXPECT_DOUBLE_EQ(a.points[i].u,b.points[i].u);
    }
}

TEST(Simulation, ActuatorIsLimitedAtEachStep) {
    InputDriveModel m; PIDController pid({10.,5.,1.,-1.,1.});
    SimulationConfig c; c.setpoint=100.;
    auto r=runSimulation(m,pid,c);
    for (auto p:r.points) { EXPECT_LE(p.u,1.); EXPECT_GE(p.u,-1.); }
}

TEST(Simulation, DetectsNumericDivergence) {
    LogisticModel m(1000.,1000.,0.); PIDController pid({1.,0.,0.,-10.,10.});
    SimulationConfig c; c.setpoint=10.; c.maxSteps=100;
    auto r=runSimulation(m,pid,c);
    EXPECT_EQ(r.reason,StopReason::Diverged);
    EXPECT_LT(r.points.size(),101u);
}

TEST(Simulation, InvalidConfiguration) {
    DiscreteIntegrator m; PIDController pid;
    SimulationConfig c; c.maxSteps=0;
    EXPECT_THROW(runSimulation(m,pid,c),std::invalid_argument);
}

TEST(Application, SelectsVariantModels) {
    EXPECT_EQ(makeModel(1)->code(),"1.4");
    EXPECT_EQ(makeModel(2)->code(),"2.8");
    EXPECT_EQ(makeModel(3)->code(),"3.2");
    EXPECT_THROW(makeModel(4),std::invalid_argument);
}

TEST(Application, SelectsIndividualControllerSettings) {
    EXPECT_DOUBLE_EQ(defaultPID("1.4").kp,0.1);
    EXPECT_DOUBLE_EQ(defaultPID("2.8").ki,0.5);
    EXPECT_DOUBLE_EQ(defaultPID("3.2").kd,0.1);
    EXPECT_THROW(defaultPID("bad"),std::invalid_argument);
}

TEST(Application, RejectsMalformedMenuInput) {
    std::istringstream in("1x\n2\n");
    std::ostringstream out;
    EXPECT_EQ(readInt("model",1,3,in,out),2);
}

TEST(Application, EofIsHandled) {
    std::istringstream in("");
    std::ostringstream out;
    EXPECT_EQ(runApplication(in,out),0);
    EXPECT_NE(out.str().find("Ввод завершён"),std::string::npos);
}

TEST(Csv, OutputsHeaderAndCorrectNumberOfRows) {
    DiscreteIntegrator m; PIDController pid;
    SimulationConfig c; c.maxSteps=2;
    const auto result=runSimulation(m,pid,c);
    const std::filesystem::path file="test_result.csv";
    ASSERT_TRUE(writeSimulationCsv(file,result));
    std::ifstream in(file);
    std::string line;
    ASSERT_TRUE(static_cast<bool>(std::getline(in,line)));
    EXPECT_EQ(line,"k;t;g;y;e;u;y_open");
    int count=0;
    while(std::getline(in,line)) ++count;
    EXPECT_EQ(count,3);
    in.close();
    std::filesystem::remove(file);
}
