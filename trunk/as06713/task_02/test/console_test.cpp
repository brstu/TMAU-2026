#include "simulation.hpp"
#include <gtest/gtest.h>
#include <sstream>
#include <algorithm>

namespace {
struct Dialog : testing::Test {
    std::ostringstream screen, csv;
    int run(const std::string& answers) {
        std::istringstream input(answers);
        return lab::console(input, screen, csv);
    }
};

TEST_F(Dialog, WarningPrecedesFirstRow) {
    ASSERT_EQ(run("1\n2\n0\n1.2\n2\n3\n3\n"), 0);
    const auto table = screen.str().find("k\t");
    ASSERT_NE(table, std::string::npos);
    EXPECT_LT(screen.str().find("неустойчива"), table);
    EXPECT_NE(csv.str().find("1.10;Импульс;1;1;0;2\n"), std::string::npos);
}

TEST_F(Dialog, DefaultsProduceTwentyOneRowsAndHeader) {
    ASSERT_EQ(run(std::string(8, '\n')), 0);
    const auto data = csv.str();
    EXPECT_EQ(std::count(data.begin(), data.end(), '\n'), 22);
    EXPECT_EQ(screen.str().find("Предупреждение"), std::string::npos);
}

TEST_F(Dialog, RejectsInvalidChoiceAndTrailingText) {
    ASSERT_EQ(run("4\n2\n3\n0\n0.7x\n0.7\n0.8\n1\n"), 0);
    EXPECT_NE(screen.str().find("Введите число"), std::string::npos);
    EXPECT_NE(csv.str().find("2.4;Синус;0;0;0;0"), std::string::npos);
}

TEST_F(Dialog, RepeatsZeroTimeStep) {
    ASSERT_EQ(run("3\n1\n1\n2\n1\n0.5\n1\n0\n0.25\n1\n"), 0);
    EXPECT_NE(csv.str().find("3.8;Ступень;1;0.25;2;1.125"), std::string::npos);
}

TEST_F(Dialog, EndOfInputCancelsRun) {
    EXPECT_NE(run("1\n"), 0);
    EXPECT_TRUE(csv.str().empty());
}

TEST_F(Dialog, InterruptWhileReadingCoefficient) {
    EXPECT_NE(run("1\n2\n0\n"), 0);
    EXPECT_NE(screen.str().find("Ввод прерван"), std::string::npos);
}

TEST_F(Dialog, FailingCsvIsReported) {
    csv.setstate(std::ios::badbit);
    EXPECT_NE(run(std::string(8, '\n')), 0);
    EXPECT_NE(screen.str().find("Ошибка записи"), std::string::npos);
}
}
