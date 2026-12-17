#ifndef SIMULATION_H
#define SIMULATION_H

#include "Model.h"
#include "PIDController.h"

#include <string>
#include <vector>

/** @brief Режим выполнения моделирования. */
enum class SimulationMode { FixedSteps = 1, UntilTolerance = 2 };

/** @brief Результаты одного шага моделирования. */
struct SimulationPoint {
    int tau;
    double setpoint;
    double output;
    double error;
    double control;
};

/** @brief Параметры запуска ПИД-моделирования. */
struct SimulationConfig {
    SimulationMode mode = SimulationMode::FixedSteps;
    int steps = 100;
    double tolerance = 0.01;
    int maxSteps = 10000;
    int stableSteps = 5;
    double initialValue = 0.0;
    double setpoint = 1.0;
    double deltaT = 0.1;
};

/** @brief Выполняет замкнутое моделирование объекта с ПИД-регулятором. */
std::vector<SimulationPoint> runPIDSimulation(
    const Model& model, PIDController& controller, const SimulationConfig& config);

/** @brief Сохраняет результаты моделирования в CSV-файл. */
bool savePIDCsv(const std::vector<SimulationPoint>& points,
                const std::string& modelName, const std::string& fileName);

#endif
