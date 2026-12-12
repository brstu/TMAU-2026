#include "PIDController.hpp"
#include <algorithm>
#include <stdexcept>

PIDController::PIDController(double kp, double ki, double kd, double dt,
                             double minOutput, double maxOutput,
                             double minIntegral, double maxIntegral)
    : kp_(kp), ki_(ki), kd_(kd), dt_(dt),
      minOutput_(minOutput), maxOutput_(maxOutput),
      minIntegral_(minIntegral), maxIntegral_(maxIntegral) {
    if (dt_ <= 0.0 || minOutput_ > maxOutput_ || minIntegral_ > maxIntegral_)
        throw std::invalid_argument("Invalid PID limits or time step");
}

double PIDController::update(double error) {
    const double candidateIntegral = std::clamp(integral_ + error*dt_,
                                                  minIntegral_, maxIntegral_);
    const double derivative = first_ ? 0.0 : (error-previousError_)/dt_;
    const double raw = kp_*error + ki_*candidateIntegral + kd_*derivative;
    const double output = std::clamp(raw, minOutput_, maxOutput_);

    const bool pushingHigh = raw > maxOutput_ && error > 0.0;
    const bool pushingLow  = raw < minOutput_ && error < 0.0;
    if (!pushingHigh && !pushingLow) integral_ = candidateIntegral;

    previousError_=error;
    first_=false;
    return output;
}

void PIDController::reset() {
    integral_=0.0;
    previousError_=0.0;
    first_=true;
}