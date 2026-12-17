#include <gtest/gtest.h>

#include <iostream>
#include <sstream>
#include <streambuf>
#include <string>

#include "ConsoleUI.h"

namespace
{
// Подменяет std::cin и std::cout на время жизни объекта.
class StreamRedirect
{
public:
    explicit StreamRedirect(const std::string& input)
        : in(input)
    {
        std::cin.clear();
        oldCin = std::cin.rdbuf(in.rdbuf());
        oldCout = std::cout.rdbuf(out.rdbuf());
    }

    ~StreamRedirect()
    {
        std::cin.rdbuf(oldCin);
        std::cout.rdbuf(oldCout);
    }

    std::string output() const { return out.str(); }

private:
    std::istringstream in;
    std::ostringstream out;
    std::streambuf* oldCin = nullptr;
    std::streambuf* oldCout = nullptr;
};
} // namespace

TEST(ConsoleUITest, WarnsAboutUnstableLinearModel)
{
    // steps, model=1, a=1.2, b1=1, b2=0, b3=0, impact=step
    StreamRedirect redirect("5\n1\n1.2\n1\n0\n0\n1\n");

    ConsoleUI ui(false);
    ui.run();

    EXPECT_NE(redirect.output().find("unstable"), std::string::npos);
}

TEST(ConsoleUITest, NoWarningForStableLinearModel)
{
    StreamRedirect redirect("5\n1\n0.5\n1\n0\n0\n1\n");

    ConsoleUI ui(false);
    ui.run();

    const std::string text = redirect.output();
    EXPECT_EQ(text.find("unstable"), std::string::npos);
    EXPECT_EQ(text.find("boundary"), std::string::npos);
}

TEST(ConsoleUITest, WarnsAboutMarginalLinearModel)
{
    // |z| = 1 -> граница устойчивости
    StreamRedirect redirect("5\n1\n1.0\n1\n0\n0\n1\n");

    ConsoleUI ui(false);
    ui.run();

    EXPECT_NE(redirect.output().find("boundary"), std::string::npos);
}

TEST(ConsoleUITest, RunsSquareRootModelWithoutWarning)
{
    // steps, model=2, a=0.5, b=1, impact=impulse
    StreamRedirect redirect("3\n2\n0.5\n1\n2\n");

    ConsoleUI ui(false);
    ui.run();

    const std::string text = redirect.output();
    EXPECT_NE(text.find("Results saved to results.csv"), std::string::npos);
    EXPECT_EQ(text.find("unstable"), std::string::npos);
}

TEST(ConsoleUITest, RunsLinearDecayModelWithoutWarning)
{
    // steps, model=3, a=1, h=0.1, y0=1, impact=step
    StreamRedirect redirect("3\n3\n1\n0.1\n1\n1\n");

    ConsoleUI ui(false);
    ui.run();

    const std::string text = redirect.output();
    EXPECT_NE(text.find("Results saved to results.csv"), std::string::npos);
    EXPECT_EQ(text.find("unstable"), std::string::npos);
}

TEST(ConsoleUITest, RejectsInvalidStepCount)
{
    // "abc" не число, затем корректные 5 шагов
    StreamRedirect redirect("abc\n5\n1\n0.5\n1\n0\n0\n3\n");

    ConsoleUI ui(false);
    ui.run();

    EXPECT_NE(redirect.output().find("Enter a number from 1 to 1000"),
              std::string::npos);
}

TEST(ConsoleUITest, RejectsInvalidCoefficient)
{
    // "xyz" не число, затем корректное a = 0.5
    StreamRedirect redirect("3\n1\nxyz\n0.5\n1\n0\n0\n1\n");

    ConsoleUI ui(false);
    ui.run();

    EXPECT_NE(redirect.output().find("Please enter a valid number"),
              std::string::npos);
}
