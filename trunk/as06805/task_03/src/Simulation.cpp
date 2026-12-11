#include "Simulation.h"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace tmau::control {

namespace {

void validate(const SimulationConfig& config) {
    if (!std::isfinite(config.setpoint)) {
        throw std::invalid_argument("Simulation: setpoint must be finite");
    }
    if (config.mode == SimulationMode::FixedSteps) {
        if (config.steps < 1) {
            throw std::invalid_argument("Simulation: steps must be at least 1");
        }
    } else {
        if (!std::isfinite(config.epsilon) || config.epsilon <= 0.0) {
            throw std::invalid_argument("Simulation: epsilon must be positive");
        }
        if (config.settleHold < 1) {
            throw std::invalid_argument("Simulation: settleHold must be at least 1");
        }
        if (config.maxSteps < 1) {
            throw std::invalid_argument("Simulation: maxSteps must be at least 1");
        }
    }
}

bool toleranceConfirmed(double error,
                        const SimulationConfig& config,
                        int& withinTolerance) {
    if (std::abs(error) > config.epsilon) {
        withinTolerance = 0;
        return false;
    }
    ++withinTolerance;
    return withinTolerance >= config.settleHold;
}

}  // namespace

ClosedLoopSimulator::ClosedLoopSimulator(std::unique_ptr<IPlant> plant,
                                         const SimulationConfig& config)
    : plant_(std::move(plant)), config_(config) {
    if (!plant_) {
        throw std::invalid_argument("Simulation: plant must not be null");
    }
    validate(config_);

    const double plantStep = plant_->sampleTime();
    if (std::abs(plantStep - config_.controller.sampleTime) > 1e-12) {
        throw std::invalid_argument(
            "Simulation: controller sampleTime must match plant sampleTime");
    }
}

SimulationResult ClosedLoopSimulator::run() {
    plant_->reset();
    PidRegulator regulator(config_.controller);

    SimulationResult result;
    const int limit = config_.mode == SimulationMode::FixedSteps
                          ? config_.steps
                          : config_.maxSteps;
    result.samples.reserve(static_cast<std::size_t>(limit));

    double output = plant_->output();
    int withinTolerance = 0;
    bool stopped = false;

    for (int k = 0; k < limit; ++k) {
        const double error = config_.setpoint - output;
        const double control = regulator.update(error);
        output = plant_->step(control);

        Sample sample;
        sample.index = k + 1;
        sample.time = (k + 1) * plant_->sampleTime();
        sample.setpoint = config_.setpoint;
        sample.output = output;
        sample.control = control;
        sample.error = config_.setpoint - output;
        sample.saturated = regulator.saturated();
        result.samples.push_back(sample);

        if (config_.mode == SimulationMode::UntilSettled &&
            toleranceConfirmed(sample.error, config_, withinTolerance)) {
            stopped = true;
            break;
        }
    }

    result.metrics = evaluateMetrics(result.samples,
                                      plant_->sampleTime(),
                                      config_.setpoint);
    result.stoppedByTolerance = stopped;
    if (config_.mode == SimulationMode::FixedSteps) {
        result.terminationReason = "fixed_steps";
    } else if (stopped) {
        result.terminationReason = "tolerance_reached";
    } else {
        result.terminationReason = "max_steps_reached";
    }
    result.duration = result.samples.empty() ? 0.0 : result.samples.back().time;
    return result;
}

}  // namespace tmau::control
