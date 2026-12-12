/**
 * @file PID.cpp
 * @brief Реализация дискретного ПИД-регулятора.
 */

#include "PID.h"

#include <cmath>
#include <stdexcept>

PID::PID(double Kp_, double Ki_, double Kd_, double dt_,
         double min_u_, double max_u_)
    : Kp(Kp_), Ki(Ki_), Kd(Kd_), dt(dt_), min_u(min_u_), max_u(max_u_) {
    if (!std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("dt must be finite and > 0");
    }
    if (!std::isfinite(Kp) || !std::isfinite(Ki) || !std::isfinite(Kd)) {
        throw std::invalid_argument("PID gains must be finite");
    }
    if (!std::isfinite(min_u) || !std::isfinite(max_u) || min_u > max_u) {
        throw std::invalid_argument("actuator limits must be finite and min_u <= max_u");
    }
}

void PID::reset() {
    prev_error = 0.0;
    integral = 0.0;
}

double PID::compute(double setpoint, double current_value) {
    const double error = setpoint - current_value;

    // Интеграл по методу прямоугольников.
    integral += error * dt;

    // Производная по разности назад.
    const double derivative = (error - prev_error) / dt;

    // Позиционная формула ПИД.
    double u = Kp * error + Ki * integral + Kd * derivative;

    // Anti-windup: при насыщении откатываем текущее приращение интеграла.
    if (u > max_u) {
        integral -= error * dt;
        u = max_u;
    } else if (u < min_u) {
        integral -= error * dt;
        u = min_u;
    }

    prev_error = error;
    return u;
}
