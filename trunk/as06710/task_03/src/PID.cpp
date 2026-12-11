#include "PID.h"

#include <algorithm>
#include <stdexcept>

PID::PID(double Kp_, double Ki_, double Kd_, double dt_,
         double min_u_, double max_u_)
    : Kp(Kp_), Ki(Ki_), Kd(Kd_), dt(dt_), min_u(min_u_), max_u(max_u_)
{
    if (!(dt > 0.0))
        throw std::invalid_argument("dt must be > 0");
    if (min_u > max_u)
        throw std::invalid_argument("min_u must be <= max_u");
}

void PID::reset()
{
    prev_error  = 0.0;
    prev_error2 = 0.0;
    integral    = 0.0;
}

double PID::compute(double setpoint, double current_value)
{
    const double error = setpoint - current_value;

    // Интеграл (метод прямоугольников)
    integral += error * dt;

    // Производная (разность назад)
    const double derivative = (error - prev_error) / dt;

    // Позиционная формула
    double u = Kp * error + Ki * integral + Kd * derivative;

    // Anti-windup: при насыщении откатываем интеграл
    if (u > max_u) {
        integral -= error * dt;
        u = max_u;
    } else if (u < min_u) {
        integral -= error * dt;
        u = min_u;
    }

    prev_error2 = prev_error;
    prev_error  = error;
    return u;
}