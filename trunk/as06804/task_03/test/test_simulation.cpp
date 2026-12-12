/**
 * @file test_simulation.cpp
 * @brief Тесты замкнутого контура, режимов А/Б и вывода данных.
 */

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Simulation.h"
#include "test_config.h"

namespace {

/// Уставка для демонстрационных опытов.
constexpr double kSetpoint = 2.0;

/// Допуск режима Б.
constexpr double kEps = 0.1;

} // namespace

/**
 * @brief Режим А возвращает n+1 строку, начиная с начального состояния.
 */
TEST(SimulationTest, FixedStepsReturnsInitialAndNUpdates) {
    PID pid(3.0, 2.0, 0.1, 0.1, -20.0, 20.0);
    Simulation simulation(PlantType::DiffEq38, defaultParams(PlantType::DiffEq38),
                          pid, kSetpoint, 0.0, 0.1);

    const SimResult result = simulation.runFixedSteps(50);

    ASSERT_EQ(result.rows.size(), 51u);
    EXPECT_FALSE(result.steady);
    EXPECT_EQ(result.rows.front().k, 0);
    EXPECT_DOUBLE_EQ(result.rows.front().y, 0.0);
    EXPECT_DOUBLE_EQ(result.rows.front().e, kSetpoint);
    EXPECT_DOUBLE_EQ(result.rows.front().t, 0.0);
    EXPECT_EQ(result.rows.back().k, 50);
    EXPECT_TRUE(closeTo(result.rows.back().t, 5.0, 1e-12));
}

/**
 * @brief Недопустимые настройки симуляции отвергаются конструктором.
 */
TEST(SimulationTest, RejectsInvalidSimulationSettings) {
    PID pid(1.0, 1.0, 0.0, 1.0);
    const PlantParams params = defaultParams(PlantType::Linear14);
    EXPECT_THROW(Simulation(PlantType::Linear14, params, pid, 1.0, 0.0, 0.0),
                 std::invalid_argument);
    EXPECT_THROW(Simulation(PlantType::Linear14, params, pid, 1.0, 0.0, -1.0),
                 std::invalid_argument);
    EXPECT_THROW(Simulation(PlantType::Linear14, params, pid, std::nan(""), 0.0, 1.0),
                 std::invalid_argument);
}

/**
 * @brief Отрицательное число тактов — ошибка.
 */
TEST(SimulationTest, RejectsNegativeStepCount) {
    PID pid(1.0, 1.0, 0.0, 1.0);
    Simulation simulation(PlantType::Linear14, defaultParams(PlantType::Linear14),
                          pid, 1.0, 0.0, 1.0);
    EXPECT_THROW(simulation.runFixedSteps(-1), std::invalid_argument);
}

/**
 * @brief Режим Б останавливается при удержании ошибки в допуске.
 */
TEST(SimulationTest, StopsWhenErrorStaysInsideTolerance) {
    PID pid(3.0, 2.0, 0.1, 0.1, -20.0, 20.0);
    Simulation simulation(PlantType::DiffEq38, defaultParams(PlantType::DiffEq38),
                          pid, kSetpoint, 0.0, 0.1);

    const SimResult result = simulation.runUntilSteady(kEps, 500);

    ASSERT_TRUE(result.steady);
    ASSERT_GT(result.rows.size(), 1u);
    EXPECT_LT(std::fabs(result.rows.back().e), kEps);
    EXPECT_LE(result.rows.size(), 501u);
}

/**
 * @brief Режим Б возвращает steady=false, если лимит шагов исчерпан.
 */
TEST(SimulationTest, ReportsStepLimitWithoutConvergence) {
    PID pid(0.001, 0.0, 0.0, 1.0, -10.0, 10.0);
    Simulation simulation(PlantType::Linear14, defaultParams(PlantType::Linear14),
                          pid, 1.0, 0.0, 1.0);

    const SimResult result = simulation.runUntilSteady(1e-6, 5);

    EXPECT_FALSE(result.steady);
    ASSERT_EQ(result.rows.size(), 6u);
}

/**
 * @brief Недопустимые настройки режима Б отвергаются.
 */
TEST(SimulationTest, RejectsInvalidModeBSettings) {
    PID pid(1.0, 1.0, 0.0, 1.0);
    Simulation simulation(PlantType::Linear14, defaultParams(PlantType::Linear14),
                          pid, 1.0, 0.0, 1.0);

    EXPECT_THROW(simulation.runUntilSteady(0.0, 100), std::invalid_argument);
    EXPECT_THROW(simulation.runUntilSteady(-0.1, 100), std::invalid_argument);
    EXPECT_THROW(simulation.runUntilSteady(0.1, -1), std::invalid_argument);
    EXPECT_THROW(simulation.runUntilSteady(0.1, 100, 0), std::invalid_argument);
}

/**
 * @brief Все три объекта создаются и дают конечные значения.
 */
TEST(SimulationTest, AllPlantTypesProduceFiniteTrajectories) {
    struct Case {
        PlantType type;
        double kp;
        double ki;
        double kd;
        double dt;
        double uMin;
        double uMax;
    };

    const std::vector<Case> cases = {
        {PlantType::Linear14, 1.0, 10.0, 0.0, 1.0, -100.0, 100.0},
        {PlantType::NonLinear26, 0.5, 0.5, 0.0, 1.0, 0.0, 5.0},
        {PlantType::DiffEq38, 3.0, 2.0, 0.1, 0.1, -20.0, 20.0},
    };

    for (const Case& testCase : cases) {
        PID pid(testCase.kp, testCase.ki, testCase.kd, testCase.dt,
                testCase.uMin, testCase.uMax);
        Simulation simulation(testCase.type, defaultParams(testCase.type), pid,
                              1.0, 0.0, testCase.dt);
        const SimResult result = simulation.runFixedSteps(30);

        ASSERT_EQ(result.rows.size(), 31u);
        for (const Record& row : result.rows) {
            EXPECT_TRUE(finite(row.y));
            EXPECT_TRUE(finite(row.u));
            EXPECT_TRUE(finite(row.yOpen));
        }
    }
}

/**
 * @brief Неизвестный тип объекта отвергается.
 */
TEST(SimulationTest, UnknownPlantTypeThrows) {
    const PlantParams params;
    EXPECT_THROW(makePlant(static_cast<PlantType>(99), params, 0.0, 1.0),
                 std::invalid_argument);
}

/**
 * @brief Параметры по умолчанию согласованы с моделями варианта 4.
 */
TEST(SimulationTest, DefaultParametersAreModelSpecific) {
    const PlantParams linear = defaultParams(PlantType::Linear14);
    EXPECT_DOUBLE_EQ(linear.a, 0.98);
    EXPECT_DOUBLE_EQ(linear.b, 0.1);

    const PlantParams nonLinear = defaultParams(PlantType::NonLinear26);
    EXPECT_DOUBLE_EQ(nonLinear.a1, 0.02);
    EXPECT_DOUBLE_EQ(nonLinear.a2, 0.1);
    EXPECT_DOUBLE_EQ(nonLinear.b, 0.2);

    const PlantParams diffEq = defaultParams(PlantType::DiffEq38);
    EXPECT_DOUBLE_EQ(diffEq.a1, 1.0);
    EXPECT_DOUBLE_EQ(diffEq.a2, 0.05);
    EXPECT_DOUBLE_EQ(diffEq.b, 1.0);
}

/**
 * @brief Таблица содержит заголовок и строки данных.
 */
TEST(SimulationOutputTest, PrintsHeaderAndRows) {
    PID pid(1.0, 0.0, 0.0, 1.0);
    Simulation simulation(PlantType::Linear14, defaultParams(PlantType::Linear14),
                          pid, 1.0, 0.0, 1.0);
    const SimResult result = simulation.runFixedSteps(3);

    std::ostringstream out;
    printTable(result.rows, out);
    const std::string text = out.str();

    EXPECT_NE(text.find("y_open"), std::string::npos);
    EXPECT_NE(text.find("0.0000"), std::string::npos);
}

/**
 * @brief CSV сохраняется и читается обратно с тем же числом строк.
 */
TEST(SimulationOutputTest, SavesCsvFile) {
    PID pid(1.0, 0.0, 0.0, 1.0);
    Simulation simulation(PlantType::Linear14, defaultParams(PlantType::Linear14),
                          pid, 1.0, 0.0, 1.0);
    const SimResult result = simulation.runFixedSteps(4);

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "task03_test_results.csv";

    ASSERT_TRUE(saveCsv(result.rows, path.string()));
    std::ifstream file(path);
    ASSERT_TRUE(file.good());

    std::string header;
    std::getline(file, header);
    EXPECT_EQ(header, "k,t,w,e,u,y,y_open");

    std::size_t lines = 0;
    std::string line;
    while (std::getline(file, line)) {
        ++lines;
    }
    EXPECT_EQ(lines, result.rows.size());

    file.close();
    std::filesystem::remove(path);
}

/**
 * @brief Ошибка записи в несуществующий каталог возвращает false.
 */
TEST(SimulationOutputTest, ReportsCsvWriteFailure) {
    const std::vector<Record> rows = {{0, 0.0, 1.0, 1.0, 0.0, 0.0, 0.0}};
    EXPECT_FALSE(saveCsv(rows, "no_such_directory_task03/results.csv"));
}
