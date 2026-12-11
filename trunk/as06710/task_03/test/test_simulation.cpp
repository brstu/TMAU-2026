/**
 * @file test_simulation.cpp
 * @brief Тесты замкнутого контура на моделях из ЛР №1.
 */

#include <gtest/gtest.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "PID.h"
#include "Simulation.h"

namespace
{
    template <class T>
    std::string caseName(const testing::TestParamInfo<T>& info)
    {
        return "case" + std::to_string(info.index);
    }

    PlantParams linearParams()
    {
        PlantParams p;
        p.a = 0.8;
        p.b = 0.2;
        p.delta = 0.3;
        return p;
    }

    TEST(ClosedLoop, FirstStepsMatchHandCalculation)
    {
        const auto plant = makePlant(PlantType::Linear_1_1, linearParams());
        PID pid(1.0, 0.0, 0.0, 1.0);
        Simulation sim(*plant, pid, 10.0, 0.0, 1.0);

        const auto rows = sim.runFixedSteps(3).rows;
        ASSERT_EQ(rows.size(), 4u);
        EXPECT_NEAR(rows[0].u, 10.0, 1e-12);
        EXPECT_NEAR(rows[1].y, 2.0, 1e-12);
        EXPECT_NEAR(rows[2].y, 3.2, 1e-12);
        EXPECT_NEAR(rows[3].y, 3.92, 1e-12);
        EXPECT_NEAR(rows[3].e, 10.0 - 3.92, 1e-12);
    }

    struct StaticCase
    {
        double Kp;
        double w;
    };

    class StaticErrorTest : public testing::TestWithParam<StaticCase> {};

    TEST_P(StaticErrorTest, ProportionalLeavesStaticError)
    {
        const StaticCase c = GetParam();
        const PlantParams p = linearParams();
        const auto plant = makePlant(PlantType::Linear_1_1, p);
        PID pid(c.Kp, 0.0, 0.0, 1.0, -1e6, 1e6);
        Simulation sim(*plant, pid, c.w, 0.0, 1.0);

        const double expected = p.b * c.Kp * c.w / (1.0 - p.a + p.b * c.Kp);
        EXPECT_NEAR(sim.runFixedSteps(300).rows.back().y, expected, 1e-6);
    }

    INSTANTIATE_TEST_SUITE_P(PController, StaticErrorTest, testing::Values(
        StaticCase{1.0, 10.0},
        StaticCase{4.0, 10.0},
        StaticCase{2.0, 50.0}
    ), caseName<StaticCase>);

    struct PlantCase
    {
        PlantType type;
        double dt;
        double Kp, Ki, Kd;
        double uMin, uMax;
        double w;
    };

    class ConvergenceTest : public testing::TestWithParam<PlantCase> {};

    TEST_P(ConvergenceTest, ReachesSetpoint)
    {
        const PlantCase c = GetParam();
        PlantParams p = linearParams();
        if (c.type == PlantType::Diff_3_5)
            p.b = 2.0;
        const auto plant = makePlant(c.type, p);
        PID pid(c.Kp, c.Ki, c.Kd, c.dt, c.uMin, c.uMax);
        Simulation sim(*plant, pid, c.w, 0.0, c.dt);

        const SimResult r = sim.runUntilSteady(1e-3, 5000);
        EXPECT_TRUE(r.steady);
        EXPECT_NEAR(r.rows.back().y, c.w, 1e-3);
    }

    INSTANTIATE_TEST_SUITE_P(Plants, ConvergenceTest, testing::Values(
        PlantCase{PlantType::Linear_1_1,   1.0, 2.0, 0.5, 0.0, -100.0, 100.0, 10.0},
        PlantCase{PlantType::Linear_1_1,   1.0, 2.0, 0.5, 0.0, -100.0, 100.0, 40.0},
        PlantCase{PlantType::Deadzone_2_3, 1.0, 2.0, 0.5, 0.0, -100.0, 100.0, 10.0},
        PlantCase{PlantType::Diff_3_5,     0.1, 1.0, 0.5, 0.0, -1.5,   1.5,   5.0}
    ), caseName<PlantCase>);

    TEST(ModeB, StopsAtMaxStepsWhenNotSteady)
    {
        const auto plant = makePlant(PlantType::Linear_1_1, linearParams());
        PID pid(1.0, 0.0, 0.0, 1.0);
        Simulation sim(*plant, pid, 10.0, 0.0, 1.0);

        const SimResult r = sim.runUntilSteady(0.01, 100);
        EXPECT_FALSE(r.steady);
        EXPECT_EQ(r.rows.size(), 101u);
    }

    TEST(ModeB, LastRowsAreInsideTolerance)
    {
        const auto plant = makePlant(PlantType::Linear_1_1, linearParams());
        PID pid(2.0, 2.0, 0.0, 1.0);
        Simulation sim(*plant, pid, 20.0, 0.0, 1.0);

        const SimResult r = sim.runUntilSteady(0.05, 1000, 5);
        ASSERT_TRUE(r.steady);
        ASSERT_GE(r.rows.size(), 5u);
        for (std::size_t i = r.rows.size() - 5; i < r.rows.size(); ++i)
            EXPECT_LT(std::fabs(r.rows[i].e), 0.05);
    }

    TEST(OpenLoop, LinearPlantReachesStaticGainTimesW)
    {
        const auto plant = makePlant(PlantType::Linear_1_1, linearParams());
        PID pid(1.0, 0.0, 0.0, 1.0);
        Simulation sim(*plant, pid, 10.0, 0.0, 1.0);
        EXPECT_NEAR(sim.runFixedSteps(200).rows.back().yOpen, 10.0, 1e-6);
    }

    TEST(Records, TimeAndInitialRow)
    {
        PlantParams p = linearParams();
        p.b = 2.0;
        const auto plant = makePlant(PlantType::Diff_3_5, p);
        PID pid(1.0, 0.0, 0.0, 0.1, -1.5, 1.5);
        Simulation sim(*plant, pid, 3.0, 1.0, 0.1);

        const auto rows = sim.runFixedSteps(10).rows;
        ASSERT_EQ(rows.size(), 11u);
        EXPECT_EQ(rows[0].k, 0);
        EXPECT_DOUBLE_EQ(rows[0].y, 1.0);
        EXPECT_DOUBLE_EQ(rows[0].e, 2.0);
        EXPECT_NEAR(rows[10].t, 1.0, 1e-12);
    }

    TEST(Records, RepeatedRunsGiveSameResult)
    {
        const auto plant = makePlant(PlantType::Linear_1_1, linearParams());
        PID pid(2.0, 2.0, 0.5, 1.0);
        Simulation sim(*plant, pid, 10.0, 0.0, 1.0);
        const double first = sim.runFixedSteps(20).rows.back().y;
        EXPECT_DOUBLE_EQ(sim.runFixedSteps(20).rows.back().y, first);
    }

    struct NameCase
    {
        PlantType type;
        const char* number;
    };

    class PlantSwitchTest : public testing::TestWithParam<NameCase> {};

    TEST_P(PlantSwitchTest, FactoryCreatesRequestedModel)
    {
        const auto plant = makePlant(GetParam().type, linearParams());
        EXPECT_NE(std::string(plant->getName()).find(GetParam().number), std::string::npos);
    }

    INSTANTIATE_TEST_SUITE_P(Factory, PlantSwitchTest, testing::Values(
        NameCase{PlantType::Linear_1_1,   "1.1"},
        NameCase{PlantType::Deadzone_2_3, "2.3"},
        NameCase{PlantType::Diff_3_5,     "3.5"}
    ), caseName<NameCase>);

    TEST(PlantSwitch, UnknownTypeThrows)
    {
        EXPECT_THROW(makePlant(static_cast<PlantType>(42), linearParams()), std::invalid_argument);
    }

    TEST(Output, TableHasHeaderAndAllRows)
    {
        const auto plant = makePlant(PlantType::Linear_1_1, linearParams());
        PID pid(1.0, 0.0, 0.0, 1.0);
        Simulation sim(*plant, pid, 10.0, 0.0, 1.0);

        std::ostringstream out;
        printTable(sim.runFixedSteps(4).rows, out);
        const std::string text = out.str();

        EXPECT_NE(text.find("y_open"), std::string::npos);
        int lines = 0;
        for (char ch : text)
            lines += (ch == '\n');
        EXPECT_EQ(lines, 2 + 5);
    }

    TEST(Output, CsvIsWritten)
    {
        const auto plant = makePlant(PlantType::Linear_1_1, linearParams());
        PID pid(1.0, 0.0, 0.0, 1.0);
        Simulation sim(*plant, pid, 10.0, 0.0, 1.0);

        const std::string path = "test_results.csv";
        ASSERT_TRUE(saveCsv(sim.runFixedSteps(3).rows, path));

        std::ifstream file(path);
        std::string header;
        std::getline(file, header);
        EXPECT_EQ(header, "k,t,w,e,u,y,y_open");

        int count = 0;
        for (std::string line; std::getline(file, line);)
            ++count;
        EXPECT_EQ(count, 4);

        file.close();
        std::remove(path.c_str());
    }

    TEST(Output, CsvFailsForBadPath)
    {
        EXPECT_FALSE(saveCsv({}, "no_such_dir/x/results.csv"));
    }
}