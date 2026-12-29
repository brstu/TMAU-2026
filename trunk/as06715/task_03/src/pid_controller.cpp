#include "pid_controller.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

PIDController::PIDController(const PidParameters& p) : parameters_(p) {
    if (p.kp < 0 || p.ki < 0 || p.kd < 0)
        throw std::invalid_argument("Коэффициенты ПИД не могут быть отрицательными.");
    if (p.minimum >= p.maximum)
        throw std::invalid_argument("Нижний предел должен быть меньше верхнего.");
}

double PIDController::calculate(double setpoint, double measured, double dt) {
    if (dt <= 0.0)
        throw std::invalid_argument("Шаг dt должен быть положительным.");

    const double error = setpoint - measured;
    integral_ += error * dt;
    integral_ = std::clamp(integral_, -10000.0, 10000.0);

    const double derivative = initialized_ ? (error - previousError_) / dt : 0.0;

    double output = parameters_.kp * error
        + parameters_.ki * integral_
        + parameters_.kd * derivative;
    output = std::clamp(output, parameters_.minimum, parameters_.maximum);

    // Anti-windup: если вышли за предел и ошибка тянет ещё дальше — откатываем интеграл
    if ((output >= parameters_.maximum && error > 0.0) ||
        (output <= parameters_.minimum && error < 0.0)) {
        integral_ -= error * dt;
        integral_ = std::clamp(integral_, -10000.0, 10000.0);
    }

    previousError_ = error;
    initialized_ = true;
    return output;
}

void PIDController::reset() {
    integral_ = 0.0;
    previousError_ = 0.0;
    initialized_ = false;
}