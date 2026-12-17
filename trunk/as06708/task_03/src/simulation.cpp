/**
 * @file simulation.cpp
 * @brief Implementation of the closed-loop simulation engine.
 */
#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace tmau {

namespace {

/**
 * @brief Outcome of checking the stopping conditions at one simulation step.
 */
enum class StepOutcome {
    Continue, ///< Simulation should continue.
    Steady,   ///< Steady-state window reached in Mode B.
    Diverged  ///< Plant output became non-finite.
};

/**
 * @brief Validate simulation parameters.
 * @param config Simulation configuration.
 * @throws std::invalid_argument if a parameter is invalid.
 */
void validateConfig(const SimulationConfig& config) {
    if (config.mode == SimulationMode::FixedSteps && config.steps == 0) {
        throw std::invalid_argument("Simulation parameter 'steps' must be positive");
    }
    if (config.maxSteps == 0) {
        throw std::invalid_argument("Simulation parameter 'maxSteps' must be positive");
    }
    if (config.steadyWindow == 0) {
        throw std::invalid_argument(
            "Simulation parameter 'steadyWindow' must be positive");
    }
    if (config.epsilon < 0.0) {
        throw std::invalid_argument(
            "Simulation parameter 'epsilon' must be non-negative");
    }
    if (config.dt <= 0.0) {
        throw std::invalid_argument("Simulation parameter 'dt' must be positive");
    }
    if (!std::isfinite(config.setpoint) || !std::isfinite(config.initialY) ||
        !std::isfinite(config.initialU) || !std::isfinite(config.epsilon) ||
        !std::isfinite(config.dt)) {
        throw std::invalid_argument(
            "Simulation parameters must be finite numbers");
    }
    if (config.usePlantInputLimits) {
        if (!std::isfinite(config.plantInputMin) ||
            !std::isfinite(config.plantInputMax)) {
            throw std::invalid_argument(
                "Plant input limits must be finite numbers");
        }
        if (config.plantInputMin > config.plantInputMax) {
            throw std::invalid_argument(
                "Plant input lower limit must not exceed the upper limit");
        }
    }
}

/**
 * @brief Check whether the Mode B steady-state stopping rule is satisfied.
 * @param config Simulation configuration.
 * @param error Current regulation error.
 * @param consecutiveInsideBand Counter of consecutive samples inside the band.
 * @return @c StepOutcome::Steady when the window is reached, otherwise
 *         @c StepOutcome::Continue.
 */
StepOutcome checkSteadyState(const SimulationConfig& config, double error,
                             std::size_t& consecutiveInsideBand) {
    if (config.mode != SimulationMode::UntilSteady) {
        return StepOutcome::Continue;
    }
    if (std::abs(error) > config.epsilon) {
        consecutiveInsideBand = 0;
        return StepOutcome::Continue;
    }
    ++consecutiveInsideBand;
    if (consecutiveInsideBand >= config.steadyWindow) {
        return StepOutcome::Steady;
    }
    return StepOutcome::Continue;
}

} // namespace

SimulationResult runSimulation(IModel& plant, PidController& controller,
                               const SimulationConfig& config) {
    validateConfig(config);
    controller.reset();

    SimulationResult result;
    result.mode = config.mode;

    const std::size_t limit =
        (config.mode == SimulationMode::FixedSteps) ? config.steps
                                                    : config.maxSteps;

    double y = config.initialY;
    double yPrev = config.initialY;
    double uPrev = config.initialU;

    std::size_t consecutiveInsideBand = 0;

    for (std::size_t k = 0; k < limit; ++k) {
        const double error = config.setpoint - y;
        const double u =
            config.usePlantInputLimits
                ? controller.update(error, config.plantInputMin,
                                    config.plantInputMax)
                : controller.update(error);
        const PidTerms& terms = controller.terms();

        SimulationSample sample;
        sample.step = k;
        sample.time = static_cast<double>(k) * config.dt;
        sample.setpoint = config.setpoint;
        sample.y = y;
        sample.error = error;
        sample.u = u;
        sample.p = terms.proportional;
        sample.i = terms.integral;
        sample.d = terms.derivative;
        sample.saturated = terms.saturated || terms.plantSaturated;
        result.samples.push_back(sample);

        // Mode B: the error has to remain inside the epsilon band for the
        // requested number of consecutive samples.
        StepOutcome outcome =
            checkSteadyState(config, error, consecutiveInsideBand);
        if (outcome == StepOutcome::Continue) {
            // The plant equation is evaluated with the control signal
            // calculated at the current step, exactly as in a real
            // sampled-data system.
            const double yNext = plant.next_step(y, yPrev, u, uPrev);
            if (!std::isfinite(yNext)) {
                // Stop gracefully and keep the samples collected so far so
                // that the caller can still print and save a partial result.
                outcome = StepOutcome::Diverged;
            } else {
                yPrev = y;
                y = yNext;
                uPrev = u;
            }
        }

        if (outcome != StepOutcome::Continue) {
            if (outcome == StepOutcome::Steady) {
                result.steadyReached = true;
            } else {
                result.diverged = true;
            }
            break;
        }
    }

    result.stepsExecuted = result.samples.size();
    result.finalError = result.samples.empty() ? 0.0 : result.samples.back().error;
    return result;
}

SimulationMetrics computeMetrics(const SimulationResult& result, double dt,
                                 double tolerance) {
    SimulationMetrics metrics;

    if (result.samples.empty()) {
        metrics.settlingTime = -1.0;
        return metrics;
    }
    if (dt <= 0.0) {
        throw std::invalid_argument("Metric sampling period 'dt' must be positive");
    }
    if (tolerance < 0.0) {
        throw std::invalid_argument("Metric tolerance must be non-negative");
    }

    const double setpoint = result.samples.front().setpoint;
    const double absoluteSetpoint = std::abs(setpoint);
    const double band =
        tolerance * (absoluteSetpoint > 0.0 ? absoluteSetpoint : 1.0);

    double maxAbsError = 0.0;
    double maxPositiveDeviation = 0.0;

    for (const SimulationSample& sample : result.samples) {
        maxAbsError = std::max(maxAbsError, std::abs(sample.error));

        // Overshoot is measured in the direction of the setpoint.
        const double deviation = (sample.y - setpoint) * (setpoint >= 0.0 ? 1.0 : -1.0);
        maxPositiveDeviation = std::max(maxPositiveDeviation, deviation);

        metrics.iae += std::abs(sample.error) * dt;
        metrics.ise += sample.error * sample.error * dt;
    }

    metrics.maxAbsError = maxAbsError;
    if (absoluteSetpoint > 0.0) {
        metrics.overshootPercent =
            100.0 * maxPositiveDeviation / absoluteSetpoint;
    } else {
        metrics.overshootPercent = maxPositiveDeviation > 0.0 ? 100.0 : 0.0;
    }

    // Settling time: the first sample after which the error never leaves the
    // tolerance band again.
    std::size_t settlingIndex = result.samples.size();
    for (std::size_t i = result.samples.size(); i > 0; --i) {
        if (std::abs(result.samples[i - 1].error) > band) {
            settlingIndex = i;
            break;
        }
        settlingIndex = i - 1;
    }
    if (settlingIndex < result.samples.size()) {
        metrics.settlingTime = result.samples[settlingIndex].time;
    } else {
        metrics.settlingTime = -1.0;
    }

    const std::size_t tailCount =
        std::max<std::size_t>(1, result.samples.size() / 10);
    const std::size_t tailStart = result.samples.size() - tailCount;
    double tailError = 0.0;
    for (std::size_t i = tailStart; i < result.samples.size(); ++i) {
        tailError += std::abs(result.samples[i].error);
    }
    metrics.steadyStateError = tailError / static_cast<double>(tailCount);

    return metrics;
}

const char* simulationModeName(SimulationMode mode) noexcept {
    switch (mode) {
    case SimulationMode::FixedSteps:
        return "Режим А: фиксированное число шагов";
    case SimulationMode::UntilSteady:
        return "Режим Б: до достижения установившегося режима";
    }
    return "Неизвестный режим";
}

} // namespace tmau
