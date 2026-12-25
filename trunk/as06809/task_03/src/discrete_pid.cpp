/**
 * @file discrete_pid.cpp
 * @brief Реализация дискретного инкрементного ПИД-регулятора.
 */

#include "discrete_pid.hpp"

#include <algorithm>
#include <cmath>

namespace var16_sau {

DiscretePidController::DiscretePidController(const RegulatorCoeffs& coeffs) : coeffs_(coeffs) {
    if (!std::isfinite(coeffs_.kp) || !std::isfinite(coeffs_.ki) || !std::isfinite(coeffs_.kd)) {
        throw PidParameterException("Коэффициенты Kp, Ki, Kd должны быть конечными числами.");
    }
    if (!std::isfinite(coeffs_.minOut) || !std::isfinite(coeffs_.maxOut)
        || coeffs_.minOut >= coeffs_.maxOut) {
        throw PidParameterException("Нижний предел сигнала управления должен быть меньше верхнего.");
    }
}

double DiscretePidController::evaluate(double setpoint, double measurement, double timeStep) {
    if (!std::isfinite(setpoint) || !std::isfinite(measurement)) {
        throw PidParameterException("Уставка и измеренное значение должны быть конечными числами.");
    }
    if (!std::isfinite(timeStep) || timeStep <= 0.0) {
        throw PidParameterException("Шаг квантования delta_t должен быть строго положительным.");
    }

    const double errCurr = setpoint - measurement;
    if (!started_) {
        prevErr1_ = 0.0;
        prevErr2_ = 0.0;
        started_ = true;
    }

    const double pTerm = coeffs_.kp * (errCurr - prevErr1_);
    const double iTerm = coeffs_.ki * errCurr * timeStep;
    const double dTerm = (coeffs_.kd / timeStep) * (errCurr - 2.0 * prevErr1_ + prevErr2_);

    const double rawU = storedU_ + pTerm + iTerm + dTerm;
    const double limitedU = std::clamp(rawU, coeffs_.minOut, coeffs_.maxOut);

    prevErr2_ = prevErr1_;
    prevErr1_ = errCurr;
    storedU_ = limitedU;
    return limitedU;
}

void DiscretePidController::resetMemory() noexcept {
    storedU_ = 0.0;
    prevErr1_ = 0.0;
    prevErr2_ = 0.0;
    started_ = false;
}

const RegulatorCoeffs& DiscretePidController::coeffs() const noexcept {
    return coeffs_;
}

double DiscretePidController::lastSignal() const noexcept {
    return storedU_;
}

} // namespace var16_sau
