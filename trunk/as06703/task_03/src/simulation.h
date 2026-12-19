/**
 * @file simulation.h
 * @brief Замкнутая симуляция объекта с ПИД-регулятором.
 */

#ifndef SIMULATION_H
#define SIMULATION_H

#include "models.h"
#include "pid.h"

#include <string>
#include <vector>

/**
 * @brief Режимы симуляции.
 */
enum class SimulationMode {
    FixedSteps = 1,   ///< Режим А: фиксированное число шагов n.
    UntilError = 2    ///< Режим Б: до достижения |e| <= epsilon.
};

/**
 * @brief Параметры запуска симуляции.
 */
struct SimulationRequest {
    SimulationMode mode = SimulationMode::FixedSteps;
    int fixedSteps = 20;        ///< n для режима А.
    double epsilon = 1e-3;      ///< Порог |e| для режима Б.
    int maxSteps = 10000;       ///< Предохранитель от бесконечного цикла.
    double setpoint = 1.0;      ///< Заданное значение w.
    double dt = 0.1;            ///< Шаг дискретизации.
    double initialY = 0.0;      ///< Начальное y(0).
};

/**
 * @brief Одна строка таблицы результатов.
 */
struct SimulationRecord {
    int step;
    double time;
    double setpoint;
    double error;
    double control;
    double output;
};

/**
 * @brief Выполнить замкнутую симуляцию.
 */
std::vector<SimulationRecord> runClosedLoop(Model& model,
                                            PIDController& pid,
                                            const SimulationRequest& request);

/**
 * @brief Вывести таблицу результатов в консоль.
 */
void printTable(const std::vector<SimulationRecord>& rows);

/**
 * @brief Сохранить результаты в CSV.
 */
bool saveCsv(const std::vector<SimulationRecord>& rows,
             const std::string& fileName);

#endif