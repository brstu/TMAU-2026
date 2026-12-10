#pragma once

#include "InputSignals.h"
#include "ObjectModel.h"

#include <cmath>
#include <functional>
#include <stdexcept>
#include <vector>

struct SimulationPoint {
    int tau;
    int step;
    double time;
    double input;
    double output;
};

using InputFunction = std::function<double(int)>;

inline std::vector<SimulationPoint> simulate(
    Model& model,
    int steps,
    double dt,
    const InputFunction& inputFunction
) {
    if (steps < 1 || steps > 100000) {
        throw std::invalid_argument(
            "Количество шагов должно быть от 1 до 100000."
        );
    }

    if (!std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument(
            "Шаг интегрирования должен быть положительным."
        );
    }

    if (!inputFunction) {
        throw std::invalid_argument(
            "Функция входного воздействия не задана."
        );
    }

    model.reset();

    std::vector<SimulationPoint> result;
    result.reserve(static_cast<std::size_t>(steps));

    for (int tau = 0; tau < steps; ++tau) {
        const double input = inputFunction(tau);
        const double output = model.advance(input, dt);

        result.push_back({
            tau,
            tau + 1,
            (tau + 1) * dt,
            input,
            output
        });
    }

    return result;
}

inline std::vector<SimulationPoint> simulate(
    Model& model,
    InputSignal signal,
    int steps,
    double dt
) {
    return simulate(
        model,
        steps,
        dt,
        [signal](int tau) {
            return inputValue(signal, tau);
        }
    );
}