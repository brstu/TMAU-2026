#include "PIDController.h"

PIDController::PIDController(double p, double i, double d, double step, double min_u, double max_u)
    : kp(p), ki(i), kd(d), dt(step), u_min(min_u), u_max(max_u), integral(0), prev_err(0) {}

double PIDController::compute(double target, double current) {
    double err = target - current;
    
    integral += err * dt;
    double deriv = (err - prev_err) / dt;
    
    double u = kp * err + ki * integral + kd * deriv;
    
    // Anti-windup
    if (u > u_max) {
        u = u_max;
        integral -= err * dt;
    } else if (u < u_min) {
        u = u_min;
        integral -= err * dt;
    }
    
    prev_err = err;
    return u;
}

void PIDController::reset() {
    integral = 0.0;
    prev_err = 0.0;
}