#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "CommandLine.h"

namespace {

using namespace tmau::control;

CliOptions parse(std::vector<std::string> arguments) {
    std::vector<char*> argv;
    argv.reserve(arguments.size());
    for (std::string& argument : arguments) {
        argv.push_back(argument.data());
    }
    return parseCommandLine(static_cast<int>(argv.size()), argv.data());
}

TEST(CommandLineTest, DefaultsMatchLinearPlant) {
    const CliOptions options = parse({"program"});
    EXPECT_FALSE(options.showHelp);
    EXPECT_FALSE(options.demo);
    EXPECT_FALSE(options.interactive);
    EXPECT_TRUE(options.printTable);
    EXPECT_EQ(options.simulation.plant, PlantKind::LinearSecondOrder);
    EXPECT_EQ(options.simulation.mode, SimulationMode::FixedSteps);
    EXPECT_DOUBLE_EQ(options.simulation.controller.gains.kp, 0.5);
    EXPECT_DOUBLE_EQ(options.simulation.controller.gains.ki, 0.2);
    EXPECT_DOUBLE_EQ(options.simulation.controller.gains.kd, 0.02);
    EXPECT_DOUBLE_EQ(options.simulation.controller.sampleTime, 1.0);
    EXPECT_DOUBLE_EQ(options.simulation.setpoint, 2.0);
    EXPECT_EQ(options.simulation.steps, 150);
}

TEST(CommandLineTest, PlantOptionAppliesItsDefaults) {
    const CliOptions options = parse({"program", "--plant", "ode"});
    EXPECT_EQ(options.simulation.plant, PlantKind::FirstOrderOde);
    EXPECT_DOUBLE_EQ(options.simulation.controller.sampleTime, 0.1);
    EXPECT_DOUBLE_EQ(options.simulation.controller.gains.kp, 2.0);
    EXPECT_DOUBLE_EQ(options.simulation.controller.gains.ki, 1.5);
    EXPECT_DOUBLE_EQ(options.simulation.controller.gains.kd, 0.05);
}

TEST(CommandLineTest, CustomGainIsNotOverwrittenByPlantDefaults) {
    const CliOptions options = parse(
        {"program", "--kp", "1.5", "--plant", "friction"});
    EXPECT_EQ(options.simulation.plant, PlantKind::Friction);
    EXPECT_DOUBLE_EQ(options.simulation.controller.gains.kp, 1.5);
    EXPECT_DOUBLE_EQ(options.simulation.controller.gains.ki, 0.3);
}

TEST(CommandLineTest, ModeBParametersAreParsed) {
    const CliOptions options = parse({"program", "--mode", "B", "--eps", "0.005",
                                      "--hold", "3", "--max-steps", "500"});
    EXPECT_EQ(options.simulation.mode, SimulationMode::UntilSettled);
    EXPECT_DOUBLE_EQ(options.simulation.epsilon, 0.005);
    EXPECT_EQ(options.simulation.settleHold, 3);
    EXPECT_EQ(options.simulation.maxSteps, 500);
}

TEST(CommandLineTest, ControllerLawZeroesUnusedChannels) {
    const CliOptions p = parse({"program", "--controller", "P"});
    EXPECT_DOUBLE_EQ(p.simulation.controller.gains.ki, 0.0);
    EXPECT_DOUBLE_EQ(p.simulation.controller.gains.kd, 0.0);

    const CliOptions pi = parse({"program", "--controller", "PI"});
    EXPECT_DOUBLE_EQ(pi.simulation.controller.gains.ki, 0.2);
    EXPECT_DOUBLE_EQ(pi.simulation.controller.gains.kd, 0.0);
}

TEST(CommandLineTest, ParsesOutputAndSimulationSettings) {
    const CliOptions options = parse(
        {"program", "--setpoint", "1,5", "--steps", "42", "--dt", "0.5",
         "--u-min", "-1", "--u-max", "4", "--csv", "out/run.csv",
         "--no-table"});
    EXPECT_DOUBLE_EQ(options.simulation.setpoint, 1.5);
    EXPECT_EQ(options.simulation.steps, 42);
    EXPECT_DOUBLE_EQ(options.simulation.controller.sampleTime, 0.5);
    EXPECT_DOUBLE_EQ(options.simulation.controller.limits.min, -1.0);
    EXPECT_DOUBLE_EQ(options.simulation.controller.limits.max, 4.0);
    EXPECT_EQ(options.csvPath.string(), "out/run.csv");
    EXPECT_FALSE(options.printTable);
}

TEST(CommandLineTest, DemoAndFlagOptions) {
    const CliOptions demo = parse({"program", "--demo", "out"});
    EXPECT_TRUE(demo.demo);
    EXPECT_EQ(demo.demoDirectory.string(), "out");

    const CliOptions defaultDemo = parse({"program", "--demo"});
    EXPECT_TRUE(defaultDemo.demo);
    EXPECT_EQ(defaultDemo.demoDirectory.string(), "results");

    const CliOptions help = parse({"program", "--help"});
    EXPECT_TRUE(help.showHelp);

    const CliOptions list = parse({"program", "--list"});
    EXPECT_TRUE(list.listPlants);

    const CliOptions quiet = parse({"program", "--quiet"});
    EXPECT_TRUE(quiet.quiet);
    EXPECT_FALSE(quiet.printTable);
}

TEST(CommandLineTest, RejectsUnknownAndIncompleteOptions) {
    EXPECT_THROW(parse({"program", "--unknown"}), CliError);
    EXPECT_THROW(parse({"program", "unexpected"}), CliError);
    EXPECT_THROW(parse({"program", "--plant"}), CliError);
    EXPECT_THROW(parse({"program", "--plant", "rocket"}), CliError);
    EXPECT_THROW(parse({"program", "--mode", "C"}), CliError);
    EXPECT_THROW(parse({"program", "--controller", "PD"}), CliError);
    EXPECT_THROW(parse({"program", "--setpoint", "abc"}), CliError);
    EXPECT_THROW(parse({"program", "--steps", "1.5"}), CliError);
}

TEST(CommandLineTest, RejectsInvalidRanges) {
    EXPECT_THROW(parse({"program", "--steps", "0"}), CliError);
    EXPECT_THROW(parse({"program", "--dt", "0"}), CliError);
    EXPECT_THROW(parse({"program", "--u-min", "5", "--u-max", "5"}), CliError);
    EXPECT_THROW(parse({"program", "--mode", "B", "--eps", "0"}), CliError);
    EXPECT_THROW(parse({"program", "--mode", "B", "--hold", "0"}), CliError);
    EXPECT_THROW(parse({"program", "--mode", "B", "--max-steps", "0"}), CliError);
}

TEST(CommandLineTest, PromptAcceptsDefaults) {
    std::istringstream input("\n\n\n\n\n\n\n\n\n\n\n");
    std::ostringstream output;
    const SimulationConfig config = promptSimulation(input, output);

    EXPECT_EQ(config.plant, PlantKind::LinearSecondOrder);
    EXPECT_EQ(config.mode, SimulationMode::FixedSteps);
    EXPECT_DOUBLE_EQ(config.setpoint, 2.0);
    EXPECT_EQ(config.steps, 150);
    EXPECT_DOUBLE_EQ(config.controller.gains.kp, 0.5);
    EXPECT_DOUBLE_EQ(config.controller.gains.ki, 0.2);
    EXPECT_DOUBLE_EQ(config.controller.gains.kd, 0.02);
    EXPECT_DOUBLE_EQ(config.controller.sampleTime, 1.0);
}

TEST(CommandLineTest, PromptReadsModeBAndPiSettings) {
    std::istringstream input(
        "2\nB\n1.5\n0.01\n3\n50\nPI\n2\n0.6\n0.05\n1\n0\n10\n");
    std::ostringstream output;
    const SimulationConfig config = promptSimulation(input, output);

    EXPECT_EQ(config.plant, PlantKind::Friction);
    EXPECT_EQ(config.mode, SimulationMode::UntilSettled);
    EXPECT_DOUBLE_EQ(config.setpoint, 1.5);
    EXPECT_DOUBLE_EQ(config.epsilon, 0.01);
    EXPECT_EQ(config.settleHold, 3);
    EXPECT_EQ(config.maxSteps, 50);
    EXPECT_DOUBLE_EQ(config.controller.gains.kp, 2.0);
    EXPECT_DOUBLE_EQ(config.controller.gains.ki, 0.6);
    EXPECT_DOUBLE_EQ(config.controller.gains.kd, 0.0);
}

TEST(CommandLineTest, PromptRetriesAfterInvalidPlant) {
    std::istringstream input(
        "rocket\n1\n\n\n\n\n\n\n\n\n\n\n");
    std::ostringstream output;
    const SimulationConfig config = promptSimulation(input, output);

    EXPECT_EQ(config.plant, PlantKind::LinearSecondOrder);
    EXPECT_NE(output.str().find("unknown plant"), std::string::npos);
}

TEST(CommandLineTest, PromptThrowsOnEndOfInput) {
    std::istringstream input("");
    std::ostringstream output;
    EXPECT_THROW(promptSimulation(input, output), CliError);
}

}  // namespace
