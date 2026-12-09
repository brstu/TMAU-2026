#include "PidRegulator.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace tmau::control {

namespace {

void requireFinite(double value, const char* name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string("PidRegulator: '") + name +
                                    "' must be finite");
    }
}

}  // namespace

PidRegulator::PidRegulator(const PidConfig& config) : config_(config) {
    requireFinite(config_.gains.kp, "kp");
    requireFinite(config_.gains.ki, "ki");
    requireFinite(config_.gains.kd, "kd");
    requireFinite(config_.sampleTime, "sampleTime");
    requireFinite(config_.limits.min, "limits.min");
    requireFinite(config_.limits.max, "limits.max");

    if (!(config_.sampleTime > 0.0)) {
        throw std::invalid_argument("PidRegulator: sampleTime must be positive");
    }
    if (!(config_.limits.min < config_.limits.max)) {
        throw std::invalid_argument("PidRegulator: limits.min must be less than limits.max");
    }

    output_ = std::clamp(0.0, config_.limits.min, config_.limits.max);
}

double PidRegulator::update(double error) {
    requireFinite(error, "error");

    const PidGains& gains = config_.gains;
    const double dt = config_.sampleTime;

    const double delta = gains.kp * (error - previousError_) +
                         gains.ki * dt * error +
                         gains.kd * (error - 2.0 * previousError_ + previousPreviousError_) / dt;

    // Инкрементная форма: накопленным состоянием является сам выход u.
    // Ограничение выхода не даёт интегратору «разгоняться» за пределы
    // исполнительного устройства, а при смене знака ошибки регулятор
    // сразу уменьшает сигнал.
    saturated_ = false;
    double next = output_ + delta;
    if (next > config_.limits.max) {
        next = config_.limits.max;
        saturated_ = true;
    } else if (next < config_.limits.min) {
        next = config_.limits.min;
        saturated_ = true;
    }

    output_ = next;
    previousPreviousError_ = previousError_;
    previousError_ = error;
    if (saturated_) {
        ++saturationCount_;
    }
    return output_;
}

void PidRegulator::reset() {
    output_ = std::clamp(0.0, config_.limits.min, config_.limits.max);
    previousError_ = 0.0;
    previousPreviousError_ = 0.0;
    saturated_ = false;
    saturationCount_ = 0;
}

}  // namespace tmau::control
