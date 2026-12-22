#include <gtest/gtest.h>
#include <sstream>
#include "Input.h"

TEST(InputTests, ReadIntAcceptsLowerAndUpperBounds) {
    std::istringstream input("1\n5\n");
    std::ostringstream output;
    EXPECT_EQ(readInt("n: ", 1, 5, input, output), 1);
    EXPECT_EQ(readInt("n: ", 1, 5, input, output), 5);
}

TEST(InputTests, ReadIntRejectsTextAndOutOfRangeThenRetries) {
    std::istringstream input("abc\n0\n3\n");
    std::ostringstream output;
    EXPECT_EQ(readInt("n: ", 1, 5, input, output), 3);
    EXPECT_NE(output.str().find("Ошибка"), std::string::npos);
}

TEST(InputTests, ReadIntThrowsWhenInputEnds) {
    std::istringstream input;
    std::ostringstream output;
    EXPECT_THROW(readInt("n: ", 1, 5, input, output), InputEnded);
}

TEST(InputTests, ReadCoefReturnsDefaultForEmptyLine) {
    std::istringstream input("\n");
    std::ostringstream output;
    EXPECT_DOUBLE_EQ(readCoef("a", 0.75, input, output), 0.75);
}

TEST(InputTests, ReadCoefAcceptsMinimumAndMaximum) {
    std::istringstream input("-2.5\n2.5\n");
    std::ostringstream output;
    EXPECT_DOUBLE_EQ(readCoef("a", 0.0, -2.5, 2.5, input, output), -2.5);
    EXPECT_DOUBLE_EQ(readCoef("b", 0.0, -2.5, 2.5, input, output), 2.5);
}

TEST(InputTests, ReadCoefRejectsTrailingTextAndOutOfRangeValues) {
    std::istringstream input("1.2 extra\n9\n-0.5\n");
    std::ostringstream output;
    EXPECT_DOUBLE_EQ(readCoef("a", 0.0, -1.0, 1.0, input, output), -0.5);
    EXPECT_NE(output.str().find("Ошибка"), std::string::npos);
}

TEST(InputTests, ReadCoefThrowsWhenInputEnds) {
    std::istringstream input;
    std::ostringstream output;
    EXPECT_THROW(readCoef("a", 0.5, input, output), InputEnded);
}
