/**
 * @file recurrent_pid.cpp
 * @brief Реализация дискретного рекуррентного ПИД-регулятора.
 */

#include "recurrent_pid.hpp"

#include <algorithm>
#include <cmath>

namespace var17_pid {

RecurrentPidController::RecurrentPidController(const ControllerTuning& tuning) : tuning_(tuning) {
    if (!std::isfinite(tuning_.kp) || !std::isfinite(tuning_.ki) || !std::isfinite(tuning_.kd)) {
        throw ControllerParamError("Коэффициенты Kp, Ki, Kd должны быть конечными числами.");
    }
    if (!std::isfinite(tuning_.lowerLimit) || !std::isfinite(tuning_.upperLimit)
        || tuning_.lowerLimit >= tuning_.upperLimit) {
        throw ControllerParamError("Нижний предел управления должен быть строго меньше верхнего.");
    }
}

double RecurrentPidController::update(double targetValue, double actualValue, double deltaT) {
    if (!std::isfinite(targetValue) || !std::isfinite(actualValue)) {
        throw ControllerParamError("Уставка и измеренный выход должны быть конечными числами.");
    }
    if (!std::isfinite(deltaT) || deltaT <= 0.0) {
        throw ControllerParamError("Шаг времени delta_t должен быть положительным конечным числом.");
    }

    const double err0 = targetValue - actualValue;
    if (!initialized_) {
        prevError1_ = 0.0;
        prevError2_ = 0.0;
        initialized_ = true;
    }

    const double deltaP = tuning_.kp * (err0 - prevError1_);
    const double deltaI = tuning_.ki * err0 * deltaT;
    const double deltaD = (tuning_.kd / deltaT) * (err0 - 2.0 * prevError1_ + prevError2_);

    const double unbounded = lastOutput_ + deltaP + deltaI + deltaD;
    const double bounded = std::clamp(unbounded, tuning_.lowerLimit, tuning_.upperLimit);

    prevError2_ = prevError1_;
    prevError1_ = err0;
    lastOutput_ = bounded;
    return bounded;
}

void RecurrentPidController::clearHistory() noexcept {
    lastOutput_ = 0.0;
    prevError1_ = 0.0;
    prevError2_ = 0.0;
    initialized_ = false;
}

const ControllerTuning& RecurrentPidController::tuning() const noexcept {
    return tuning_;
}

double RecurrentPidController::currentSignal() const noexcept {
    return lastOutput_;
}

} // namespace var17_pid
