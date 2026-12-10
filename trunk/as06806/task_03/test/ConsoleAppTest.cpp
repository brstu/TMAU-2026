#include <gtest/gtest.h>

#include <sstream>

#include "ConsoleApp.h"

TEST(ConsoleAppTest, RunsOde33InModeAToCompletion) {
    std::istringstream input("1\n1.0\n1.0\n0.1\n4.2\n6.5\n0.35\n-250\n250\n50\n1\n10\n");
    std::ostringstream output;

    ConsoleApp app(input, output);
    const int rc = app.run("");

    EXPECT_EQ(rc, 0);
    const std::string text = output.str();
    EXPECT_NE(text.find("Модель 3.3 (ОДУ Эйлера)"), std::string::npos);
    EXPECT_NE(text.find("Выполнено шагов:         10"), std::string::npos);
}

TEST(ConsoleAppTest, RunsLinear19InModeBToConvergence) {
    std::istringstream input("2\n0.5\n0.2\n0.1\n1.0\n0.42\n0.22\n0.06\n-250\n250\n40\n2\n0.05\n300\n");
    std::ostringstream output;

    ConsoleApp app(input, output);
    const int rc = app.run("");

    EXPECT_EQ(rc, 0);
    const std::string text = output.str();
    EXPECT_NE(text.find("Модель 1.9 (линейная)"), std::string::npos);
    EXPECT_NE(text.find("Режим достигнут:         да"), std::string::npos);
}

TEST(ConsoleAppTest, RejectsInvalidModelChoiceOrInvalidBounds) {
    std::istringstream badChoice("9\n");
    std::ostringstream out1;
    ConsoleApp app1(badChoice, out1);
    EXPECT_EQ(app1.run(""), 1);

    std::istringstream badBounds("1\n1.0\n1.0\n0.1\n2.0\n1.0\n0.1\n100\n10\n");
    std::ostringstream out2;
    ConsoleApp app2(badBounds, out2);
    EXPECT_EQ(app2.run(""), 1);
    EXPECT_NE(out2.str().find("Umin не может превышать Umax"), std::string::npos);
}
