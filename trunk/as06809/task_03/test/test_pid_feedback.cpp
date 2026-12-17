#include "discrete_pid.hpp"
#include "dynamic_plants.hpp"
#include "feedback_loop.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <string>

namespace var16_sau {
namespace {

TEST(DiscretePidSuite, ProportionalLawReactsToErrorIncrement) {
    DiscretePidController pid({2.0, 0.0, 0.0, -100.0, 100.0});
    EXPECT_DOUBLE_EQ(pid.evaluate(32.0, 20.0, 0.5), 24.0);
    EXPECT_DOUBLE_EQ(pid.evaluate(32.0, 26.0, 0.5), 12.0);
    EXPECT_DOUBLE_EQ(pid.lastSignal(), 12.0);
}

TEST(DiscretePidSuite, PidLawComputesAllThreeComponents) {
    DiscretePidController pid({1.0, 0.6, 0.25, -100.0, 100.0});
    EXPECT_NEAR(pid.evaluate(10.0, 0.0, 0.5), 18.0, 1e-12);
    EXPECT_NEAR(pid.evaluate(10.0, 0.0, 0.5), 16.0, 1e-12);

    pid.resetMemory();
    EXPECT_DOUBLE_EQ(pid.lastSignal(), 0.0);
}

TEST(DiscretePidSuite, ClampsControlToActuatorLimits) {
    DiscretePidController pid({15.0, 5.0, 0.0, -25.0, 40.0});
    EXPECT_DOUBLE_EQ(pid.evaluate(100.0, 0.0, 1.0), 40.0);
    EXPECT_DOUBLE_EQ(pid.evaluate(-100.0, 0.0, 1.0), -25.0);
}

TEST(DiscretePidSuite, ValidatesCoefficientsAndInputs) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(DiscretePidController({nanVal, 0.0, 0.0, -10.0, 10.0}), PidParameterException);
    EXPECT_THROW(DiscretePidController({1.0, 0.0, 0.0, 10.0, 10.0}), PidParameterException);
    EXPECT_THROW(DiscretePidController({1.0, 0.0, 0.0, 15.0, -5.0}), PidParameterException);

    DiscretePidController pid({1.0, 0.1, 0.0, -10.0, 10.0});
    EXPECT_THROW(pid.evaluate(nanVal, 0.0, 0.1), PidParameterException);
    EXPECT_THROW(pid.evaluate(1.0, 0.0, 0.0), PidParameterException);
}

TEST(FeedbackLoopSuite, ModeARunsFixedIterationsAndSettles) {
    ThirdOrderDelayPlant16 plant(0.5, 0.25, 0.1, 0.15, 20.0);
    DiscretePidController pid({1.5, 0.45, 0.25, -100.0, 100.0});
    FeedbackLoopEngine engine(plant, pid);

    EngineOptions opt;
    opt.rule = TerminationRule::FixedIterations;
    opt.setpoint = 60.0;
    opt.initialOutput = 20.0;
    opt.timeStep = 0.5;
    opt.maxIterations = 80;

    const auto series = engine.runLoop(opt);
    ASSERT_EQ(series.size(), 81u);
    EXPECT_EQ(series.front().stepIndex, 0);
    EXPECT_DOUBLE_EQ(series.front().output, 20.0);
    EXPECT_NEAR(series.back().output, 60.0, 0.1);
}

TEST(FeedbackLoopSuite, ModeBStopsWhenErrorEntersToleranceZone) {
    TanhCubicPlant210 plant(0.85, 0.02, 10.0);
    DiscretePidController pid({0.05, 0.04, 0.005, -20.0, 20.0});
    FeedbackLoopEngine engine(plant, pid);

    EngineOptions opt;
    opt.rule = TerminationRule::ErrorTolerance;
    opt.setpoint = 35.0;
    opt.initialOutput = 10.0;
    opt.timeStep = 1.0;
    opt.maxIterations = 300;
    opt.epsilon = 0.05;
    opt.confirmTicks = 3;

    const auto series = engine.runLoop(opt);
    EXPECT_LT(series.size(), 301u);
    EXPECT_LE(std::abs(series.back().error), 0.05);
}

TEST(FeedbackLoopSuite, SavesCsvAndRejectsBadOptions) {
    QuadraticDecayEulerPlant34 plant(0.01, 5.0);
    DiscretePidController pid({1.0, 0.2, 0.0, -20.0, 20.0});
    FeedbackLoopEngine engine(plant, pid);

    EngineOptions badOpt;
    badOpt.maxIterations = 0;
    EXPECT_THROW(engine.runLoop(badOpt), ModelDomainException);

    EngineOptions okOpt;
    okOpt.maxIterations = 4;
    const auto series = engine.runLoop(okOpt);

    const std::string csvFile = "var16_unit_export.csv";
    FeedbackLoopEngine::saveCsv(csvFile, series);

    std::ifstream in(csvFile);
    ASSERT_TRUE(in.is_open());
    std::string header;
    std::getline(in, header);
    EXPECT_EQ(header, "tau,t,w,y,e,u");
    in.close();
    std::remove(csvFile.c_str());
}

} // namespace
} // namespace var16_sau
