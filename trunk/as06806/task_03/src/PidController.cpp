/**
 * @file PidController.cpp
 * @brief Реализация дискретного инкрементного ПИД-регулятора.
 */

#include "PidController.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {

bool isValidGains(const PidGains& gains) {
    if (!std::isfinite(gains.kp) || !std::isfinite(gains.ki) || !std::isfinite(gains.kd)) {
        return false;
    }
    if (!std::isfinite(gains.dt) || gains.dt <= 0.0) {
        return false;
    }
    if (!std::isfinite(gains.uMin) || !std::isfinite(gains.uMax) || gains.uMin > gains.uMax) {
        return false;
    }
    return true;
}

} // namespace

PidController::PidController(const PidGains& gains)
    : gains_(gains) {
    if (!isValidGains(gains_)) {
        throw std::invalid_argument("Некорректные параметры ПИД-регулятора или актуатора.");
    }
}

PidController PidController::fromTimeConstants(
    double k,
    double ti,
    double td,
    double dt,
    double uMin,
    double uMax,
    bool antiWindup
) {
    if (!std::isfinite(k) || !std::isfinite(td)) {
        throw std::invalid_argument("Коэффициенты K и Td должны быть конечными числами.");
    }
    double ki = 0.0;
    if (std::isfinite(ti) && ti > 0.0) {
        ki = k / ti;
    }
    PidGains gains;
    gains.kp = k;
    gains.ki = ki;
    gains.kd = k * td;
    gains.dt = dt;
    gains.uMin = uMin;
    gains.uMax = uMax;
    gains.antiWindup = antiWindup;
    return PidController(gains);
}

PidStepOutput PidController::compute(double setpoint, double measurement) {
    if (!std::isfinite(setpoint) || !std::isfinite(measurement)) {
        throw std::invalid_argument("Уставка и измеренное значение должны быть конечными.");
    }

    const double error = setpoint - measurement;
    const double dp = gains_.kp * (error - ePrev1_);
    double di = gains_.ki * error * gains_.dt;
    const double dd = (gains_.kd / gains_.dt) * (error - 2.0 * ePrev1_ + ePrev2_);

    double uCandidate = uPrev_ + dp + di + dd;
    if (gains_.antiWindup) {
        if ((uCandidate > gains_.uMax && error > 0.0) || (uCandidate < gains_.uMin && error < 0.0)) {
            di = 0.0;
            uCandidate = uPrev_ + dp + dd;
        }
    }

    const double uClamped = std::clamp(uCandidate, gains_.uMin, gains_.uMax);
    const bool saturated = (uCandidate > gains_.uMax) || (uCandidate < gains_.uMin);

    ePrev2_ = ePrev1_;
    ePrev1_ = error;
    uPrev_ = uClamped;

    PidStepOutput out;
    out.error = error;
    out.pIncrement = dp;
    out.iIncrement = di;
    out.dIncrement = dd;
    out.control = uClamped;
    out.saturated = saturated;
    return out;
}

void PidController::reset() {
    uPrev_ = 0.0;
    ePrev1_ = 0.0;
    ePrev2_ = 0.0;
}

double PidController::q0() const {
    return gains_.kp + gains_.ki * gains_.dt + (gains_.kd / gains_.dt);
}

double PidController::q1() const {
    return -(gains_.kp + 2.0 * (gains_.kd / gains_.dt));
}

double PidController::q2() const {
    return gains_.kd / gains_.dt;
}
