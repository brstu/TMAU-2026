#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "model.h"
#include "pid_controller.h"
#include <cstddef>
#include <vector>

/** @brief Одна строка результатов моделирования. */
struct Sample {
    std::size_t tau;
    double setpoint;
    double error;
    double control;
    double output;
};

/** @brief Параметры запуска симуляции. */
struct SimulationOptions {
    std::size_t steps = 100;
    double initialY = 0.0;
    double setpoint = 20.0;
    double dt = 0.1;
    double tolerance = 0.01;
    bool stopOnTolerance = false;
    std::size_t maximumSteps = 10000;
};

/** @brief Выполняет замкнутое моделирование объекта с ПИД-регулятором. */
class Simulator {
public:
    std::vector<Sample> run(const Model& model, PidController& controller,
                            const SimulationOptions& options) const;
};

#endif
