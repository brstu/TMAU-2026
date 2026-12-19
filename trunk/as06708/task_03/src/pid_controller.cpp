/**
 * @file pid_controller.cpp
 * @brief Implementation of the discrete PID controller.
 */
#include "pid_controller.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace tmau {

namespace {

/**
 * @brief Check that a value is finite.
 * @param value Value to check.
 * @param name Human-readable parameter name for the error message.
 * @throws std::invalid_argument if @p value is NaN or infinity.
 */
void requireFinite(double value, const char* name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string("PID parameter '") + name +
                                    "' must be a finite number");
    }
}

} // namespace

PidController::PidController(const PidConfig& config) : config_(config) {
    validate(config_);
}

void PidController::validate(const PidConfig& config) {
    requireFinite(config.kp, "kp");
    requireFinite(config.ki, "ki");
    requireFinite(config.kd, "kd");
    requireFinite(config.dt, "dt");
    requireFinite(config.uMin, "uMin");
    requireFinite(config.uMax, "uMax");

    if (config.dt <= 0.0) {
        throw std::invalid_argument("PID parameter 'dt' must be positive");
    }
    if (config.uMin > config.uMax) {
        throw std::invalid_argument(
            "PID parameter 'uMin' must not exceed 'uMax'");
    }
}

double PidController::update(double error) {
    return update(error, -std::numeric_limits<double>::infinity(),
                  std::numeric_limits<double>::infinity());
}

double PidController::update(double error, double actuatorMin,
                             double actuatorMax) {
    if (!std::isfinite(error)) {
        throw std::invalid_argument("PID error must be a finite number");
    }
    if (std::isnan(actuatorMin) || std::isnan(actuatorMax) ||
        actuatorMin > actuatorMax) {
        throw std::invalid_argument("PID actuator limits are invalid");
    }

    const double proportional = config_.kp * error;

    // The derivative is calculated from the error difference.  On the very
    // first call there is no history, so the derivative term is suppressed to
    // avoid a derivative kick.
    const double derivative =
        hasPreviousError_
            ? config_.kd * (error - previousError_) / config_.dt
            : 0.0;

    // The active saturation range is the intersection of the controller
    // output range and the downstream plant input range.
    const double activeMin = std::max(config_.uMin, actuatorMin);
    const double activeMax = std::min(config_.uMax, actuatorMax);
    if (activeMin > activeMax) {
        throw std::invalid_argument(
            "PID output limits and actuator limits do not overlap");
    }

    const double integralCandidate =
        integral_ + config_.ki * error * config_.dt;
    double rawOutput = proportional + integralCandidate + derivative;

    // Conditional integration anti-windup.  The integral is allowed to grow
    // only up to the value that saturates the active output range.  If the
    // proportional (or derivative) term alone is already outside the range,
    // the integral is frozen instead of being driven further.  When the error
    // reverses, the integral is allowed to unwind.
    if (config_.antiWindup) {
        if (rawOutput > activeMax && error > 0.0) {
            integral_ = std::max(
                integral_, activeMax - proportional - derivative);
            rawOutput = proportional + integral_ + derivative;
        } else if (rawOutput < activeMin && error < 0.0) {
            integral_ = std::min(
                integral_, activeMin - proportional - derivative);
            rawOutput = proportional + integral_ + derivative;
        } else {
            integral_ = integralCandidate;
            rawOutput = proportional + integral_ + derivative;
        }
    } else {
        integral_ = integralCandidate;
        rawOutput = proportional + integral_ + derivative;
    }

    const bool saturated =
        rawOutput > config_.uMax || rawOutput < config_.uMin;
    const double output =
        std::clamp(rawOutput, config_.uMin, config_.uMax);

    // The plant may saturate the control signal further downstream.  The
    // equality checks report saturation when the signal is exactly at the
    // limit and the error still pushes it outwards.
    const bool plantSaturated =
        output > actuatorMax || output < actuatorMin ||
        (output == actuatorMax && error > 0.0) ||
        (output == actuatorMin && error < 0.0);

    terms_.proportional = proportional;
    terms_.integral = integral_;
    terms_.derivative = derivative;
    terms_.output = output;
    terms_.saturated = saturated;
    terms_.plantSaturated = plantSaturated;

    previousError_ = error;
    hasPreviousError_ = true;

    return output;
}

void PidController::reset() {
    integral_ = 0.0;
    previousError_ = 0.0;
    hasPreviousError_ = false;
    terms_ = PidTerms{};
}

void PidController::setConfig(const PidConfig& config) {
    validate(config);
    config_ = config;
    reset();
}

} // namespace tmau
