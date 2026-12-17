#include <gtest/gtest.h>

#include <sstream>

#include "console.hpp"


TEST(Console, ReadDoubleUsesDefaultOnEmptyOrInvalid) {
    std::istringstream in("\nabc\n2.5\n");
    std::ostringstream out;
    Console console(in, out);

    EXPECT_DOUBLE_EQ(console.readDouble("x", 7.0), 7.0);
    EXPECT_DOUBLE_EQ(console.readDouble("x", 7.0), 7.0);
    EXPECT_DOUBLE_EQ(console.readDouble("x", 7.0), 2.5);
}

TEST(Console, ReadPositiveRejectsZeroAndNegative) {
    std::istringstream in("0\n-1\n3\n");
    std::ostringstream out;
    Console console(in, out);

    EXPECT_DOUBLE_EQ(console.readPositive("dt", 0.1), 0.1);
    EXPECT_DOUBLE_EQ(console.readPositive("dt", 0.1), 0.1);
    EXPECT_DOUBLE_EQ(console.readPositive("dt", 0.1), 3.0);
}

TEST(Console, ReadStepsValidatesRange) {
    std::istringstream in("\n0\n100001\n12\n");
    std::ostringstream out;
    Console console(in, out);

    EXPECT_EQ(console.readSteps(), DEFAULT_STEPS);
    EXPECT_EQ(console.readSteps(), DEFAULT_STEPS);
    EXPECT_EQ(console.readSteps(), DEFAULT_STEPS);
    EXPECT_EQ(console.readSteps(), 12);
}

TEST(Console, ReadLimitsFallsBackIfMinExceedsMax) {
    std::istringstream in("10\n5\n");
    std::ostringstream out;
    Console console(in, out);

    const auto [uMin, uMax] = console.readLimits();

    EXPECT_DOUBLE_EQ(uMin, DEFAULT_U_MIN);
    EXPECT_DOUBLE_EQ(uMax, DEFAULT_U_MAX);
}

TEST(Console, ReadConfigSelectsMode) {
    {
        std::istringstream in("1\n30\n");
        std::ostringstream out;
        const SimConfig config = Console(in, out).readConfig();
        EXPECT_EQ(config.mode, Mode::FixedSteps);
        EXPECT_EQ(config.steps, 30);
    }
    {
        std::istringstream in("2\n0.5\n");
        std::ostringstream out;
        const SimConfig config = Console(in, out).readConfig();
        EXPECT_EQ(config.mode, Mode::Tolerance);
        EXPECT_DOUBLE_EQ(config.epsilon, 0.5);
    }
}

TEST(Console, CreateModelBuildsSelectedPlant) {
    std::istringstream in("\n\n\n\n\n\n\n\n\n");
    std::ostringstream out;
    Console console(in, out);

    EXPECT_EQ(console.createModel(1)->name(), "Model 1.6");
    EXPECT_EQ(console.createModel(2)->name(), "Model 2.10");
    EXPECT_EQ(console.createModel(3)->name(), "Model 3.4");
}

TEST(Console, ReadGainsDefaultsToTunedValues) {
    std::istringstream in("\n\n\n");
    std::ostringstream out;
    Console console(in, out);

    const PidGains gains = console.readGains(2);

    EXPECT_DOUBLE_EQ(gains.kp, defaultGains(2).kp);
    EXPECT_DOUBLE_EQ(gains.ki, defaultGains(2).ki);
    EXPECT_DOUBLE_EQ(gains.kd, defaultGains(2).kd);
}
