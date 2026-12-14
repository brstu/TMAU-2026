#include "pid_controller.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

PidController::PidController(const PidParameters& p) : parameters_(p) {
    if (p.kp < 0 || p.ki < 0 || p.kd < 0 || p.minimum >= p.maximum)
        throw std::invalid_argument("Некорректные параметры ПИД-регулятора.");
    previousOutput_ = std::clamp(0.0, p.minimum, p.maximum);
}

double PidController::calculate(double setpoint, double measured, double dt) {
    if (dt <= 0.0) throw std::invalid_argument("Шаг dt должен быть положительным.");
    const double error = setpoint - measured;
    integral_ += error * dt;
    integral_ = std::clamp(integral_, -10000.0, 10000.0);
    const double derivative = initialized_ ? (error - previousError_) / dt : 0.0;
    double output = parameters_.kp * error
                  + parameters_.ki * integral_
                  + parameters_.kd * derivative;
    output = std::clamp(output, parameters_.minimum, parameters_.maximum);

    // Anti-windup: интегратор не накапливает ошибку при насыщении актуатора.
    if ((output >= parameters_.maximum && error > 0.0) ||
        (output <= parameters_.minimum && error < 0.0)) {
        integral_ -= error * dt;
        integral_ = std::clamp(integral_, -10000.0, 10000.0);
    }
    previousPreviousError_ = previousError_;
    previousError_ = error;
    previousOutput_ = output;
    initialized_ = true;
    return output;
}

void PidController::reset() {
    integral_ =  0.0;
        previousPreviousError_ = 0.0;
previousError_ = 0.0;
previousOutput_ = 0.0;
    initialized_ = false;
}
