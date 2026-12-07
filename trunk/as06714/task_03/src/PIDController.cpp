/**
 * @file PIDController.cpp
 * @brief Реализация дискретного ПИД-регулятора.
 */
#include "PIDController.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {

    /// Проверяет такт квантования до расчёта коэффициентов q0, q1, q2
    double checkedStep(double dt) {
        if (!(dt > 0.0) || !std::isfinite(dt)) {
            throw std::invalid_argument("PIDController: dt must be positive");
        }
        return dt;
    }

} // namespace

PIDController::PIDController(const PidGains& gains, double dt, double uMin, double uMax)
    : gains_(gains),
      dt_(checkedStep(dt)),
      uMin_(uMin),
      uMax_(uMax),
      q0_(gains.kp + gains.ki * dt_ + gains.kd / dt_),
      q1_(-gains.kp - 2.0 * gains.kd / dt_),
      q2_(gains.kd / dt_) {
    if (std::isnan(uMin) || std::isnan(uMax) || uMin > uMax) {
        throw std::invalid_argument("PIDController: uMin must not exceed uMax");
    }
    reset();
}

PIDController PIDController::fromClassic(double k, double ti, double td, double t0,
                                         double uMin, double uMax) {
    PidGains gains;
    gains.kp = k;
    gains.ki = (ti > 0.0) ? k / ti : 0.0;
    gains.kd = k * td;
    return PIDController(gains, t0, uMin, uMax);
}

double PIDController::clamp(double value) const {
    return std::min(std::max(value, uMin_), uMax_);
}

double PIDController::update(double error) {
    const double delta = q0_ * error + q1_ * e1_ + q2_ * e2_;
    const double raw = u_ + delta;
    saturated_ = (raw < uMin_ || raw > uMax_);
    u_ = clamp(raw);
    e2_ = e1_;
    e1_ = error;
    return u_;
}

void PIDController::reset(double initialOutput) {
    u_ = clamp(initialOutput);
    e1_ = 0.0;
    e2_ = 0.0;
    saturated_ = false;
}
