#include "discrete_pid.hpp"
#include <algorithm>
#include <cmath>

namespace var8_sau {

DiscretePidController::DiscretePidController(const RegulatorCoeffs& coeffs) : coeffs_(coeffs) {
    if (!std::isfinite(coeffs_.kp) || !std::isfinite(coeffs_.ki) || !std::isfinite(coeffs_.kd)) {
        throw PidParameterException("Coefficients must be finite.");
    }
    if (coeffs_.minOut >= coeffs_.maxOut) {
        throw PidParameterException("minOut must be < maxOut.");
    }
}

double DiscretePidController::evaluate(double setpoint, double measurement, double dt) {
    if (!std::isfinite(dt) || dt <= 0.0) throw PidParameterException("dt must be > 0.");
    
    double err = setpoint - measurement;
    if (!started_) { prevErr1_ = 0; prevErr2_ = 0; started_ = true; }

    // Инкрементный ПИД-регулятор
    double pTerm = coeffs_.kp * (err - prevErr1_);
    double iTerm = coeffs_.ki * err * dt;
    double dTerm = (coeffs_.kd / dt) * (err - 2.0 * prevErr1_ + prevErr2_);
    
    double rawU = storedU_ + pTerm + iTerm + dTerm;
    // Anti-windup: ограничение выходного сигнала
    double limitedU = std::clamp(rawU, coeffs_.minOut, coeffs_.maxOut);
    
    prevErr2_ = prevErr1_;
    prevErr1_ = err;
    storedU_ = limitedU;
    return limitedU;
}

void DiscretePidController::resetMemory() noexcept {
    storedU_ = 0; prevErr1_ = 0; prevErr2_ = 0; started_ = false;
}

double DiscretePidController::lastSignal() const noexcept { return storedU_; }

} // namespace var8_sau