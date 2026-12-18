/**
 * @file test_simulation.cpp
 * @brief Модульные тесты симулятора: режимы А и Б, метрики, вывод.
 */
#include <gtest/gtest.h>

#include <cmath>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "PlantFactory.h"
#include "Simulation.h"

namespace {
SimResult runDefault(PlantType type, const SimConfig& cfg) {
    auto plant = makePlant(type);
    PidController pid(defaultPid(type));
    return runSimulation(*plant, pid, cfg);
}
} // namespace

TEST(SimulationModeA, ProducesExactlyNRows) {
    SimConfig cfg;
    cfg.mode = SimMode::FixedSteps;
    cfg.steps = 37;
    const SimResult r = runDefault(PlantType::Linear, cfg);
    ASSERT_EQ(r.rows.size(), 37u);
    EXPECT_TRUE(r.finished);
}

TEST(SimulationModeA, FirstRowAndTimeAxis) {
    SimConfig cfg;
    cfg.steps = 5;
    cfg.setpoint = 40.0;
    const SimResult r = runDefault(PlantType::DiffEquation, cfg);
    EXPECT_EQ(r.rows[0].step, 0);
    EXPECT_DOUBLE_EQ(r.rows[0].y, 0.0);
    EXPECT_DOUBLE_EQ(r.rows[0].e, 40.0);
    EXPECT_NEAR(r.rows[4].t, 0.4, 1e-12);
}

TEST(SimulationModeA, ErrorIsSetpointMinusOutput) {
    SimConfig cfg;
    cfg.steps = 30;
    cfg.setpoint = 25.0;
    const SimResult r = runDefault(PlantType::Nonlinear, cfg);
    for (const SimRow& row : r.rows) {
        EXPECT_NEAR(row.e, row.w - row.y, 1e-12);
    }
}

TEST(SimulationModeA, ControlStaysInsideActuatorLimits) {
    SimConfig cfg;
    cfg.steps = 200;
    cfg.setpoint = 60.0;
    for (PlantType t : {PlantType::Linear, PlantType::Nonlinear, PlantType::DiffEquation}) {
        const SimResult r = runDefault(t, cfg);
        for (const SimRow& row : r.rows) {
            EXPECT_GE(row.u, 0.0);
            EXPECT_LE(row.u, 100.0);
        }
    }
}

TEST(SimulationModeA, AllPlantsReachSetpoint) {
    for (PlantType t : {PlantType::Linear, PlantType::Nonlinear, PlantType::DiffEquation}) {
        for (double w : {20.0, 40.0, 60.0}) {
            SimConfig cfg;
            cfg.steps = 400;
            cfg.setpoint = w;
            const SimResult r = runDefault(t, cfg);
            EXPECT_LT(std::fabs(r.rows.back().e), 1e-3)
                << plantLabel(t) << " setpoint " << w;
        }
    }
}

TEST(SimulationModeB, StopsAtFirstEntryIntoBand) {
    SimConfig cfg;
    cfg.mode = SimMode::UntilSettled;
    cfg.epsilon = 0.5;
    cfg.holdSteps = 1;
    cfg.setpoint = 40.0;
    const SimResult r = runDefault(PlantType::Linear, cfg);

    ASSERT_TRUE(r.finished);
    EXPECT_LE(std::fabs(r.rows.back().e), cfg.epsilon);
    for (std::size_t i = 0; i + 1 < r.rows.size(); ++i) {
        EXPECT_GT(std::fabs(r.rows[i].e), cfg.epsilon);
    }
}

TEST(SimulationModeB, HoldRequiresConsecutiveSteps) {
    SimConfig cfg;
    cfg.mode = SimMode::UntilSettled;
    cfg.epsilon = 0.5;
    cfg.holdSteps = 3;
    const SimResult r = runDefault(PlantType::DiffEquation, cfg);

    ASSERT_TRUE(r.finished);
    ASSERT_GE(r.rows.size(), 3u);
    for (std::size_t i = r.rows.size() - 3; i < r.rows.size(); ++i) {
        EXPECT_LE(std::fabs(r.rows[i].e), cfg.epsilon);
    }
}

TEST(SimulationModeB, SmallerEpsilonNeedsMoreSteps) {
    SimConfig loose, tight;
    loose.mode = tight.mode = SimMode::UntilSettled;
    loose.epsilon = 1.0;
    tight.epsilon = 0.001;
    const std::size_t a = runDefault(PlantType::Nonlinear, loose).rows.size();
    const std::size_t b = runDefault(PlantType::Nonlinear, tight).rows.size();
    EXPECT_LT(a, b);
}

TEST(SimulationModeB, DefaultHoldIsNotFooledByMomentaryHit) {
    // Для модели 2.3 при w = 40 выход на 1-м шаге попадает ровно в 40 и тут же уходит
    SimConfig literal;
    literal.mode = SimMode::UntilSettled;
    literal.epsilon = 0.01;
    literal.holdSteps = 1;
    const SimResult early = runDefault(PlantType::Nonlinear, literal);
    EXPECT_EQ(early.rows.size(), 2u);

    SimConfig robust = literal;
    robust.holdSteps = SimConfig{}.holdSteps;
    const SimResult settled = runDefault(PlantType::Nonlinear, robust);
    EXPECT_GT(settled.rows.size(), early.rows.size());
    EXPECT_LE(std::fabs(settled.rows.back().e), robust.epsilon);
}

TEST(SimulationModeB, MaxStepsPreventsEndlessLoop) {
    PidParams dead;           // регулятор с нулевыми коэффициентами никогда не сойдётся
    dead.dt = 1.0;
    auto plant = makePlant(PlantType::Linear);
    PidController pid(dead);

    SimConfig cfg;
    cfg.mode = SimMode::UntilSettled;
    cfg.epsilon = 0.1;
    cfg.maxSteps = 50;
    const SimResult r = runSimulation(*plant, pid, cfg);
    EXPECT_FALSE(r.finished);
    EXPECT_EQ(r.rows.size(), 50u);
}

TEST(Simulation, RejectsMismatchedTimeStep) {
    auto plant = makePlant(PlantType::DiffEquation); // dt = 0.1
    PidParams p = defaultPid(PlantType::Linear);     // dt = 1.0
    PidController pid(p);
    EXPECT_THROW(runSimulation(*plant, pid, SimConfig{}), std::invalid_argument);
}

TEST(Simulation, RejectsInvalidConfig) {
    auto plant = makePlant(PlantType::Linear);
    PidController pid(defaultPid(PlantType::Linear));

    SimConfig a;
    a.steps = 0;
    EXPECT_THROW(runSimulation(*plant, pid, a), std::invalid_argument);

    SimConfig b;
    b.mode = SimMode::UntilSettled;
    b.epsilon = -1.0;
    EXPECT_THROW(runSimulation(*plant, pid, b), std::invalid_argument);
}

TEST(Simulation, RepeatedRunsAreIdentical) {
    auto plant = makePlant(PlantType::Nonlinear);
    PidController pid(defaultPid(PlantType::Nonlinear));
    SimConfig cfg;
    cfg.steps = 40;
    const SimResult first = runSimulation(*plant, pid, cfg);
    const SimResult second = runSimulation(*plant, pid, cfg);
    ASSERT_EQ(first.rows.size(), second.rows.size());
    for (std::size_t i = 0; i < first.rows.size(); ++i) {
        EXPECT_DOUBLE_EQ(first.rows[i].y, second.rows[i].y);
        EXPECT_DOUBLE_EQ(first.rows[i].u, second.rows[i].u);
    }
}

TEST(Metrics, OvershootAndSettlingFromKnownCurve) {
    const double ys[] = {0.0, 50.0, 44.0, 40.5, 40.0};
    std::vector<SimRow> rows;
    for (int k = 0; k < 5; ++k) rows.push_back({k, k * 2.0, 40.0, ys[k], 40.0 - ys[k], 0.0});

    const SimMetrics m = computeMetrics(rows, 2.0);
    EXPECT_NEAR(m.overshootPercent, 25.0, 1e-9);   // (50-40)/40
    EXPECT_EQ(m.settlingStep, 3);                  // |e| > 0.8 до шага 2 включительно
    EXPECT_NEAR(m.settlingTime, 6.0, 1e-12);
    EXPECT_NEAR(m.finalError, 0.0, 1e-12);
}

TEST(Metrics, NoOvershootAndNotSettled) {
    std::vector<SimRow> rows;
    for (int k = 0; k < 4; ++k) rows.push_back({k, double(k), 10.0, k * 1.0, 10.0 - k, 0.0});
    const SimMetrics m = computeMetrics(rows, 1.0);
    EXPECT_DOUBLE_EQ(m.overshootPercent, 0.0);
    EXPECT_EQ(m.settlingStep, -1);
    EXPECT_NEAR(m.finalError, 7.0, 1e-12);
}

TEST(Output, TableIsTabSeparatedWithHeaderAndOneLinePerRow) {
    SimConfig cfg;
    cfg.steps = 4;
    const SimResult r = runDefault(PlantType::Linear, cfg);

    std::ostringstream out;
    printTable(out, r);
    std::istringstream in(out.str());

    std::string line;
    ASSERT_TRUE(static_cast<bool>(std::getline(in, line)));
    EXPECT_EQ(line, "Step\tt\tw\ty\te\tu");

    int rows = 0;
    while (std::getline(in, line)) {
        ++rows;
        int tabs = 0;
        for (char c : line) tabs += (c == '\t');
        EXPECT_EQ(tabs, 5) << line;           // шесть столбцов
        EXPECT_EQ(line.find(' '), std::string::npos) << line; // без пробелов-выравнивания
    }
    EXPECT_EQ(rows, 4);
}

TEST(Output, CsvRoundTrip) {
    SimConfig cfg;
    cfg.steps = 6;
    const SimResult r = runDefault(PlantType::DiffEquation, cfg);

    const std::string path = "test_tmp_output.csv";
    ASSERT_TRUE(writeCsv(path, r));

    std::ifstream in(path);
    std::string header;
    std::getline(in, header);
    EXPECT_EQ(header, "step,t,w,y,e,u");

    int rows = 0;
    std::string line;
    while (std::getline(in, line)) ++rows;
    EXPECT_EQ(rows, 6);
    in.close();
    std::remove(path.c_str());
}

TEST(Output, CsvReportsFailureForBadPath) {
    EXPECT_FALSE(writeCsv("no_such_dir_xyz/out.csv", SimResult{}));
}

TEST(Output, SummaryMentionsKeyFigures) {
    SimConfig cfg;
    cfg.steps = 100;
    const SimResult r = runDefault(PlantType::Linear, cfg);
    std::ostringstream out;
    printSummary(out, r);
    EXPECT_NE(out.str().find("Overshoot"), std::string::npos);
    EXPECT_NE(out.str().find("Settling"), std::string::npos);
}

TEST(Output, RejectsUnsafeCsvDestinations) {
    EXPECT_FALSE(writeCsv("../escaped.csv", SimResult{}));
    EXPECT_FALSE(writeCsv("not_csv.txt", SimResult{}));
    EXPECT_FALSE(writeCsv("bad\nname.csv", SimResult{}));
    EXPECT_FALSE(writeCsv("CON.csv", SimResult{}));
}

TEST(Output, SerializesCsvWithoutTemporaryFile) {
    SimConfig config;
    config.steps = 3;
    const auto result = runDefault(PlantType::Linear, config);
    std::ostringstream stream;
    printCsv(stream, result);
    const auto data = stream.str();
    EXPECT_EQ(data.find("step,t,w,y,e,u\n"), 0u);
    EXPECT_EQ(std::count(data.begin(), data.end(), '\n'), 4);
}
