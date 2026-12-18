/**
 * @file test_cli.cpp
 * @brief Модульные тесты разбора аргументов командной строки.
 */
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "CliOptions.h"

namespace {
bool parse(const std::vector<std::string>& args, CliOptions& o, std::string& err) {
    return parseArguments(args, o, err);
}
} // namespace

TEST(Cli, DefaultsUseTunedPidOfSelectedPlant) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parse({"--plant", "2"}, o, err));
    EXPECT_EQ(o.plant, PlantType::Nonlinear);
    EXPECT_DOUBLE_EQ(o.pid.kp, defaultPid(PlantType::Nonlinear).kp);
    EXPECT_FALSE(o.pidGiven);
}

TEST(Cli, ParsesModeAAndPidOverrides) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parse({"--plant", "1", "--mode", "A", "--steps", "50", "--setpoint", "30",
                       "--kp", "2", "--ki", "0.3", "--kd", "0.1", "--csv", "x.csv", "--quiet"},
                      o, err));
    EXPECT_EQ(o.sim.mode, SimMode::FixedSteps);
    EXPECT_EQ(o.sim.steps, 50);
    EXPECT_DOUBLE_EQ(o.sim.setpoint, 30.0);
    EXPECT_DOUBLE_EQ(o.pid.kp, 2.0);
    EXPECT_DOUBLE_EQ(o.pid.ki, 0.3);
    EXPECT_DOUBLE_EQ(o.pid.kd, 0.1);
    EXPECT_TRUE(o.pidGiven);
    EXPECT_EQ(o.csvPath, "x.csv");
    EXPECT_TRUE(o.quiet);
}

TEST(Cli, ParsesModeBSettings) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parse({"--mode", "b", "--eps", "0.05", "--hold", "4", "--max-steps", "999"}, o, err));
    EXPECT_EQ(o.sim.mode, SimMode::UntilSettled);
    EXPECT_DOUBLE_EQ(o.sim.epsilon, 0.05);
    EXPECT_EQ(o.sim.holdSteps, 4);
    EXPECT_EQ(o.sim.maxSteps, 999);
}

TEST(Cli, HoldDefaultsToFive) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parse({"--mode", "B"}, o, err));
    EXPECT_EQ(o.sim.holdSteps, 5);
}

TEST(Cli, PlotIsShownByDefaultAndCanBeDisabled) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parse({"--plant", "1"}, o, err));
    EXPECT_TRUE(o.plot);

    CliOptions off;
    ASSERT_TRUE(parse({"--no-plot"}, off, err));
    EXPECT_FALSE(off.plot);
}

TEST(Cli, ParsesActuatorLimits) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parse({"--umin", "-5", "--umax", "50"}, o, err));
    EXPECT_DOUBLE_EQ(o.pid.uMin, -5.0);
    EXPECT_DOUBLE_EQ(o.pid.uMax, 50.0);
}

TEST(Cli, RejectsBadValues) {
    CliOptions o;
    std::string err;
    EXPECT_FALSE(parse({"--plant", "4"}, o, err));
    EXPECT_FALSE(parse({"--plant", "abc"}, o, err));
    EXPECT_FALSE(parse({"--mode", "C"}, o, err));
    EXPECT_FALSE(parse({"--steps", "0"}, o, err));
    EXPECT_FALSE(parse({"--eps", "-1"}, o, err));
    EXPECT_FALSE(parse({"--kp", "x"}, o, err));
    EXPECT_FALSE(err.empty());
}

TEST(Cli, RejectsUnknownOptionAndMissingValue) {
    CliOptions o;
    std::string err;
    EXPECT_FALSE(parse({"--bogus", "1"}, o, err));
    EXPECT_NE(err.find("--bogus"), std::string::npos);
    EXPECT_FALSE(parse({"--setpoint"}, o, err));
    EXPECT_NE(err.find("--setpoint"), std::string::npos);
}

TEST(Cli, RejectsInvertedLimits) {
    CliOptions o;
    std::string err;
    EXPECT_FALSE(parse({"--umin", "10", "--umax", "1"}, o, err));
}

TEST(Cli, HelpFlagAndUsageText) {
    CliOptions o;
    std::string err;
    ASSERT_TRUE(parse({"--help"}, o, err));
    EXPECT_TRUE(o.help);
    EXPECT_NE(usageText().find("--plant"), std::string::npos);
}

TEST(Cli, RejectsNonFiniteAndOutOfRangeNumbers) {
    CliOptions options;
    std::string error;
    EXPECT_FALSE(parse({"--kp", "nan"}, options, error));
    EXPECT_FALSE(parse({"--setpoint", "inf"}, options, error));
    EXPECT_FALSE(parse({"--steps", "999999999999999999999999"}, options, error));
}

TEST(Cli, LastOverrideWinsAndDefaultsFollowFinalPlant) {
    CliOptions options;
    std::string error;
    ASSERT_TRUE(parse({"--kp", "2", "--plant", "1", "--kp", "3", "--plant", "3"},
                      options, error));
    EXPECT_DOUBLE_EQ(options.pid.kp, 3.0);
    EXPECT_DOUBLE_EQ(options.pid.dt, defaultPid(PlantType::DiffEquation).dt);
    EXPECT_DOUBLE_EQ(options.pid.ki, defaultPid(PlantType::DiffEquation).ki);
}
