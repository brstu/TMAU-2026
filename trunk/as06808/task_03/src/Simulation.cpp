#include "Simulation.h"

#include <algorithm>
#include <cmath>

SimulationResult Simulation::run(IPlant& plant, PidController& pid,
                                 const SimulationConfig& config) {
    SimulationResult result;
    result.samples.reserve(config.maxSteps);

    plant.reset(config.initialOutput);
    pid.reset();

    double peak = config.initialOutput;

    for (std::size_t tau = 0; tau < config.maxSteps; ++tau) {
        const double measured = plant.output();
        const double u = pid.update(config.setpoint, measured);
        const double y = plant.step(u);
        const double error = config.setpoint - y;

        result.samples.push_back(ControlSample{tau, config.setpoint, y, u, error});
        peak = std::max(peak, y);
        result.finalError = error;

        if (config.stopWhenSettled && std::abs(error) <= config.epsilon) {
            result.settled = true;
            break;
        }
    }

    if (std::abs(config.setpoint) > 1e-12) {
        result.overshoot = std::max(0.0, (peak - config.setpoint) / std::abs(config.setpoint) * 100.0);
    }

    return result;
}
