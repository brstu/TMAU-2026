#include "PidController.h"

PidController::PidController(PidGains gains, double dt, double uMin, double uMax)
    : gains_(gains), dt_(dt), uMin_(uMin), uMax_(uMax),
      integral_(0.0), previousError_(0.0), lastOutput_(0.0), hasPrevious_(false) {}

void PidController::reset() {
    integral_ = 0.0;
    previousError_ = 0.0;
    lastOutput_ = 0.0;
    hasPrevious_ = false;
}

double PidController::update(double setpoint, double measured) {
    const double error = setpoint - measured;

    const double proportional = gains_.kp * error;
    const double derivative = hasPrevious_ ? gains_.kd * (error - previousError_) / dt_ : 0.0;
    const double integralCandidate = integral_ + gains_.ki * error * dt_;

    double output = proportional + integralCandidate + derivative;

    if (output > uMax_) {
        // Насыщение сверху: интеграл растёт, только если ошибка "тянет" вниз.
        if (error < 0.0) {
            integral_ = integralCandidate;
        }
        output = uMax_;
    } else if (output < uMin_) {
        if (error > 0.0) {
            integral_ = integralCandidate;
        }
        output = uMin_;
    } else {
        integral_ = integralCandidate;
    }

    previousError_ = error;
    hasPrevious_ = true;
    lastOutput_ = output;

    return output;
}
