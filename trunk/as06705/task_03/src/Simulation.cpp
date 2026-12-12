#include "Simulation.hpp"
#include <cmath>
#include <stdexcept>

Simulation::Simulation(IPlant& plant, PIDController& controller)
    : plant_(plant), controller_(controller) {}

std::vector<Sample> Simulation::run(const SimulationConfig& cfg) {
    if (cfg.dt <= 0.0 || cfg.steps == 0 || cfg.maxSteps == 0 ||
        cfg.tolerance < 0.0 || cfg.stableSamples == 0)
        throw std::invalid_argument("Invalid simulation configuration");

    plant_.reset();
    controller_.reset();
    std::vector<Sample> result;
    const std::size_t limit = cfg.stopOnTolerance ? cfg.maxSteps : cfg.steps;
    std::size_t stable=0;
    double y=0.0;

    for (std::size_t k=0; k<limit; ++k) {
        const double error=cfg.setpoint-y;
        const double u=controller_.update(error);
        y=plant_.step(u, cfg.disturbance);
        const double nextError=cfg.setpoint-y;
        result.push_back({k, static_cast<double>(k)*cfg.dt,
                          cfg.setpoint, y, nextError, u});

        if (cfg.stopOnTolerance && std::isfinite(nextError) &&
            std::abs(nextError) <= cfg.tolerance) {
            ++stable;
        } else {
            stable = 0;
        }

        if (!std::isfinite(y) ||
            (cfg.stopOnTolerance && stable >= cfg.stableSamples)) {
            break;
        }
    }
    return result;
}