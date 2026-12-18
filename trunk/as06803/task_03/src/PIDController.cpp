#include "PIDController.h"

#include <algorithm>
#include <stdexcept>

PIDController::PIDController(double kp, double ki, double kd,
    double minOutput, double maxOutput)
    : kp_(kp),
    ki_(ki),
    kd_(kd),
    minOutput_(minOutput),
    maxOutput_(maxOutput) {

    if (minOutput_ >= maxOutput_) {
        throw std::invalid_argument("Некорректные пределы управляющего сигнала.");
    }
}

double PIDController::calculate(double setpoint, double measurement, double deltaT) {
    if (deltaT <= 0.0) {
        throw std::invalid_argument("Шаг моделирования должен быть больше нуля.");
    }

    currentError_ = setpoint - measurement;

    double derivative = 0.0;
    if (!firstStep_) {
        derivative = (currentError_ - previousError_) / deltaT;
    }

    const double candidateIntegral = integral_ + currentError_ * deltaT;

    const double candidateOutput =
        kp_ * currentError_ + ki_ * candidateIntegral + kd_ * derivative;

    const double limitedOutput =
        std::clamp(candidateOutput, minOutput_, maxOutput_);

    if (const bool canIntegrate =
        candidateOutput == limitedOutput ||
        (candidateOutput > maxOutput_ && currentError_ < 0.0) ||
        (candidateOutput < minOutput_ && currentError_ > 0.0);
        canIntegrate) {

        integral_ = candidateIntegral;
    }

    const double calculatedOutput =
        kp_ * currentError_ + ki_ * integral_ + kd_ * derivative;

    const double output =
        std::clamp(calculatedOutput, minOutput_, maxOutput_);

    previousError_ = currentError_;
    firstStep_ = false;

    return output;
}

void PIDController::reset() {
    integral_ = 0.0;
    previousError_ = 0.0;
    currentError_ = 0.0;
    firstStep_ = true;
}

double PIDController::error() const {
    return currentError_;
}
