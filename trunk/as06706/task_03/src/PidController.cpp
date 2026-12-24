#include "PidController.h"

#include <algorithm>
#include <stdexcept>

PidController::PidController(double kp,
                             double ki,
                             double kd,
                             double dt,
                             double uMin,
                             double uMax,
                             bool antiWindup)
    : kp_(kp),
      ki_(ki),
      kd_(kd),
      dt_(dt),
      uMin_(uMin),
      uMax_(uMax),
      antiWindup_(antiWindup) {
    if (!(dt_ > 0.0)) {
        throw std::invalid_argument("Шаг дискретизации dt должен быть положительным.");
    }
    if (!(uMin_ < uMax_)) {
        throw std::invalid_argument("Нижняя граница управления должна быть меньше верхней.");
    }
}

double PidController::clamp(double value) const {
    return std::max(uMin_, std::min(uMax_, value));
}

double PidController::update(double setpoint, double measured) {
    const double error = setpoint - measured;
    const double derivative = firstStep_ ? 0.0 : (error - previousError_) / dt_;
    const double integralCandidate = integral_ + error * dt_;

    const double rawOutput = kp_ * error + ki_ * integralCandidate + kd_ * derivative;
    const double limitedOutput = clamp(rawOutput);

    if (const bool saturated = (rawOutput > uMax_ && error > 0.0)
                            || (rawOutput < uMin_ && error < 0.0);
        !antiWindup_ || !saturated) {
        integral_ = integralCandidate;
    }

    previousError_ = error;
    firstStep_ = false;
    return limitedOutput;
}

void PidController::reset() {
    integral_ = 0.0;
    previousError_ = 0.0;
    firstStep_ = true;
}
