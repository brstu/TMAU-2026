/**
 * @file PidController.cpp
 * @brief Реализация дискретного ПИД-регулятора.
 */

#include "PidController.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace tmau::as06801 {

PidController::PidController(const PidParams& params, double dt) : params_(params), dt_(dt) {
    if (!std::isfinite(params.kp) || !std::isfinite(params.ki) || !std::isfinite(params.kd)) {
        throw std::invalid_argument("Коэффициенты ПИД-регулятора должны быть конечными числами");
    }
    if (params.kp < 0.0 || params.ki < 0.0 || params.kd < 0.0) {
        throw std::invalid_argument("Коэффициенты ПИД-регулятора не могут быть отрицательными");
    }
    if (!std::isfinite(params.minOutput) || !std::isfinite(params.maxOutput) ||
        params.minOutput >= params.maxOutput) {
        throw std::invalid_argument(
            "Пределы управляющего сигнала должны быть конечными и minOutput < maxOutput");
    }
    if (!std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("Шаг квантования dt должен быть положительным конечным числом");
    }
    reset();
}

void PidController::reset() {
    previousError_ = 0.0;
    previousPreviousError_ = 0.0;
    output_ = std::clamp(0.0, params_.minOutput, params_.maxOutput);
}

double PidController::update(double error) {
    if (!std::isfinite(error)) {
        throw std::invalid_argument("Ошибка регулирования должна быть конечным числом");
    }

    const double proportional = params_.kp * (error - previousError_);
    const double integral = params_.ki * dt_ * error;
    const double derivative =
        params_.kd / dt_ * (error - 2.0 * previousError_ + previousPreviousError_);

    // Инкрементная форма: u_k = sat(u_{k-1} + du_k).
    // Так как в качестве u_{k-1} хранится уже ограниченное значение, интегральная
    // составляющая не накапливается за пределами [minOutput, maxOutput] (Anti-windup).
    const double candidate = output_ + proportional + integral + derivative;
    output_ = std::clamp(candidate, params_.minOutput, params_.maxOutput);

    previousPreviousError_ = previousError_;
    previousError_ = error;
    return output_;
}

}  // namespace tmau::as06801
