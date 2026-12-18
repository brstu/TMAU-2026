#include "Simulator.h"

#include <cmath>
#include <stdexcept>

SimulationResult Simulator::run(const Model& model,
                                const InputSignal& signal,
                                int steps,
                                double dt) {
    if (steps < 0) {
        throw std::invalid_argument("Количество шагов не может быть отрицательным.");
    }
    if (!(dt > 0.0) || !std::isfinite(dt)) {
        throw std::invalid_argument("Шаг интегрирования dt должен быть положительным конечным числом.");
    }

    SimulationResult result;
    result.input.resize(static_cast<std::size_t>(steps));
    result.output.assign(static_cast<std::size_t>(steps) + 1, 0.0);

    for (int tau = 0; tau < steps; ++tau) {
        result.input[static_cast<std::size_t>(tau)] = signal.valueAt(tau);
        result.output[static_cast<std::size_t>(tau + 1)] =
            model.nextStep(tau, result.output, result.input, dt);

        if (!std::isfinite(result.output[static_cast<std::size_t>(tau + 1)])) {
            result.finite = false;
            result.failedStep = tau + 1;
            break;
        }
    }

    return result;
}
