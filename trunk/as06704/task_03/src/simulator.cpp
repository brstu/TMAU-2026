
#include "simulator.h"
#include <cmath>
#include <stdexcept>

std::vector<Sample> Simulator::run(
    const Model& model,
    PidController& controller,
    const SimulationOptions& options
) const {
    if (options.dt <= 0.0 || options.tolerance <= 0.0 ||
        options.maximumSteps == 0 || options.steps > 1000000) {
        throw std::invalid_argument("Некорректные параметры симуляции.");
    }

    const std::size_t limit = options.stopOnTolerance
        ? options.maximumSteps
        : options.steps;

    auto y = std::vector(limit + 1, 0.0);
    auto u = std::vector(limit + 1, 0.0);

    std::vector<Sample> result;
    result.reserve(limit + 1);

    y[0] = options.initialY;

    double error = options.setpoint - y[0];

    result.push_back({ 0, options.setpoint, error, 0.0, y[0] });

    for (std::size_t tau = 0; tau < limit; ++tau) {
        u[tau] = controller.calculate(
            options.setpoint,
            y[tau],
            options.dt
        );

        const double next = model.nextStep(tau, y, u, options.dt);

        const bool validNext = std::isfinite(next);

        if (validNext) {
            y[tau + 1] = next;
            error = options.setpoint - next;

            result.push_back({
                tau + 1,
                options.setpoint,
                error,
                u[tau],
                next
                });
        }

        const bool reachedTolerance = validNext &&
            options.stopOnTolerance &&
            std::abs(error) <= options.tolerance;

        if (!validNext || reachedTolerance) {
            break;
        }
    }

    return result;
}
