#include "Simulation.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {

double absolute(double value) {
    return std::abs(value);
}

}  // namespace

std::vector<SimulationRow> Simulation::run(const Model& model,
                                           PidController& pid,
                                           const SimulationConfig& config,
                                           SimulationSummary* summary) {
    if (config.maxSteps <= 0) {
        throw std::invalid_argument("Количество шагов должно быть положительным.");
    }
    if (!(config.dt > 0.0)) {
        throw std::invalid_argument("Шаг дискретизации dt должен быть положительным.");
    }

    pid.reset();

    std::vector<SimulationRow> rows;
    rows.reserve(static_cast<std::size_t>(config.maxSteps) + 1);

    std::vector<double> y(static_cast<std::size_t>(config.maxSteps) + 2, 0.0);
    std::vector<double> u(static_cast<std::size_t>(config.maxSteps) + 1, 0.0);

    rows.push_back({0, 0.0, config.setpoint, y[0], config.setpoint - y[0], 0.0});

    bool finite = true;
    if (!(config.mode == StopMode::Tolerance
          && absolute(rows.back().error) <= config.epsilon)) {
        for (int tau = 0; tau < config.maxSteps; ++tau) {
            const double command = pid.update(config.setpoint, y[static_cast<std::size_t>(tau)]);
            u[static_cast<std::size_t>(tau)] = command;
            y[static_cast<std::size_t>(tau + 1)] =
                model.nextStep(tau, y, u, config.dt);

            if (!std::isfinite(y[static_cast<std::size_t>(tau + 1)])) {
                finite = false;
                break;
            }

            rows.push_back({tau + 1,
                            (tau + 1) * config.dt,
                            config.setpoint,
                            y[static_cast<std::size_t>(tau + 1)],
                            config.setpoint - y[static_cast<std::size_t>(tau + 1)],
                            command});

            if (config.mode == StopMode::Tolerance
                && absolute(rows.back().error) <= config.epsilon) {
                break;
            }
        }
    }

    if (summary != nullptr) {
        SimulationSummary result;
        result.steps = rows.back().step;
        result.finalError = rows.back().error;
        result.maxOutput = rows.front().output;
        for (const SimulationRow& row : rows) {
            result.maxOutput = std::max(result.maxOutput, row.output);
        }

        if (config.setpoint > 1e-12) {
            result.overshootPercent =
                std::max(0.0, (result.maxOutput - config.setpoint) / config.setpoint * 100.0);
        } else {
            result.overshootPercent = std::max(0.0, result.maxOutput * 100.0);
        }

        const double band = 0.05 * std::max(absolute(config.setpoint), 1e-12);
        int lastOutsideBand = -1;
        for (std::size_t index = 0; index < rows.size(); ++index) {
            if (absolute(rows[index].error) > band) {
                lastOutsideBand = static_cast<int>(index);
            }
        }
        result.settlingStep = (lastOutsideBand + 1 <= result.steps)
                                  ? lastOutsideBand + 1
                                  : -1;

        for (std::size_t index = 1; index < rows.size(); ++index) {
            result.iae += absolute(rows[index].error) * config.dt;
            result.ise += rows[index].error * rows[index].error * config.dt;
        }

        if (config.mode == StopMode::Tolerance) {
            result.settled = finite && absolute(result.finalError) <= config.epsilon;
        } else {
            result.settled = finite && absolute(result.finalError) <= band;
        }

        *summary = result;
    }

    return rows;
}
