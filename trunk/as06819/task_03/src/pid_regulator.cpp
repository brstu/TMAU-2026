/**
 * @file pid_regulator.cpp
 * @brief Реализация дискретного инкрементного ПИД-регулятора с ограничением управляющего сигнала.
 */

#include "pid_regulator.hpp"

#include <algorithm>
#include <cmath>

namespace lab03 {

IncrementalPid::IncrementalPid(const PidGains& gains) : gains_(gains) {
    if (!std::isfinite(gains_.kp) || !std::isfinite(gains_.ki) || !std::isfinite(gains_.kd)) {
        throw RegulatorConfigError("Коэффициенты регулятора Kp, Ki, Kd должны быть конечными числами.");
    }
    if (!std::isfinite(gains_.uMin) || !std::isfinite(gains_.uMax) || gains_.uMin >= gains_.uMax) {
        throw RegulatorConfigError("Границы насыщения [uMin, uMax] заданы некорректно.");
    }
}

double IncrementalPid::compute(double setpoint, double measuredOutput, double timeStep) {
    if (!std::isfinite(setpoint) || !std::isfinite(measuredOutput)) {
        throw RegulatorConfigError("Задание w(tau) и выход y(tau) должны быть конечными числами.");
    }
    if (!std::isfinite(timeStep) || timeStep <= 0.0) {
        throw RegulatorConfigError("Шаг квантования delta_t должен быть строго положительным.");
    }

    const double errCurr = setpoint - measuredOutput;
    if (!hasHistory_) {
        errPrev1_ = 0.0;
        errPrev2_ = 0.0;
        hasHistory_ = true;
    }

    const double pDelta = gains_.kp * (errCurr - errPrev1_);
    const double iDelta = gains_.ki * errCurr * timeStep;
    const double dDelta = (gains_.kd / timeStep) * (errCurr - 2.0 * errPrev1_ + errPrev2_);

    const double rawControl = prevControl_ + pDelta + iDelta + dDelta;
    const double clampedControl = std::clamp(rawControl, gains_.uMin, gains_.uMax);

    errPrev2_ = errPrev1_;
    errPrev1_ = errCurr;
    prevControl_ = clampedControl;
    return clampedControl;
}

void IncrementalPid::reset() noexcept {
    prevControl_ = 0.0;
    errPrev1_ = 0.0;
    errPrev2_ = 0.0;
    hasHistory_ = false;
}

const PidGains& IncrementalPid::gains() const noexcept {
    return gains_;
}

double IncrementalPid::lastControl() const noexcept {
    return prevControl_;
}

} // namespace lab03
