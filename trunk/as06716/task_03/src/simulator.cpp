#include "simulator.hpp"

#include <cmath>


SimResult simulate(Model& model, PidController& pid, double setpoint, const SimConfig& config) {
    SimResult result;
    const double dt = model.sampleTime();
    const bool byTolerance = config.mode == Mode::Tolerance;
    const int limit = byTolerance ? MAX_STEPS : config.steps;

    const double y0 = model.output();
    result.samples.push_back({0, 0.0, setpoint, 0.0, y0, setpoint - y0});
    if (byTolerance && std::abs(setpoint - y0) <= config.epsilon) {
        result.converged = true;

        return result;
    }

    for (int tau = 1; tau <= limit; ++tau) {
        const double u = pid.update(setpoint - model.output());
        const double y = model.step(u);
        const double e = setpoint - y;
        result.samples.push_back({tau, tau * dt, setpoint, u, y, e});

        if (byTolerance && std::abs(e) <= config.epsilon) {
            result.converged = true;
            break;
        }
    }

    return result;
}
