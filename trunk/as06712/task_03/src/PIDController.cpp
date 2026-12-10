#include "PIDController.h"

PIDController::PIDController(double Kp, double Ki, double Kd, double dt, double u_min, double u_max)
    : Kp_(Kp), Ki_(Ki), Kd_(Kd), dt_(dt), u_min_(u_min), u_max_(u_max),
      e_prev1_(0.0), e_prev2_(0.0), u_prev_(0.0), is_first_(true) {}

void PIDController::reset() {
    e_prev1_ = e_prev2_ = u_prev_ = 0.0;
    is_first_ = true;
}

double PIDController::update(double setpoint, double measured) {
    double error = setpoint - measured;
    
    if (is_first_) {
        e_prev1_ = e_prev2_ = error;
        is_first_ = false;
    }

    // Инкрементальный закон: du = Kp*(e-e1) + Ki*e*dt + Kd*(e-2e1+e2)/dt
    double delta_u = Kp_ * (error - e_prev1_) 
                   + Ki_ * error * dt_ 
                   + Kd_ * (error - 2.0 * e_prev1_ + e_prev2_) / dt_;

    u_prev_ += delta_u;
    
    // Ограничение (Anti-windup)
    u_prev_ = std::clamp(u_prev_, u_min_, u_max_);

    e_prev2_ = e_prev1_;
    e_prev1_ = error;
    
    return u_prev_;
}