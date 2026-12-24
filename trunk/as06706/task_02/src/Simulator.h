#pragma once

#include "InputSignal.h"
#include "Model.h"

#include <vector>

/// Результат моделирования разомкнутой системы.
struct SimulationResult {
    std::vector<double> input;
    std::vector<double> output;
    bool finite = true;
    int failedStep = -1;
};

/// Движок моделирования: последовательно применяет модель к входному сигналу.
class Simulator {
public:
    /// Выполняет steps шагов. В output[0] находится начальное состояние y(0) = 0.
    static SimulationResult run(const Model& model,
                                const InputSignal& signal,
                                int steps,
                                double dt = 1.0);
};
