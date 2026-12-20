#pragma once
#include <algorithm>

class PIDController {
public:
    PIDController(double Kp, double Ki, double Kd, double dt, double u_min, double u_max);
    double update(double setpoint, double measured);
    void reset();

private:
    // Каждая переменная на новой строке
    double Kp_;
    double Ki_;
    double Kd_;
    double dt_;
    double u_min_;
    double u_max_;
    
    // Инициализация прямо в классе
    double e_prev1_ = 0.0;
    double e_prev2_ = 0.0;
    double u_prev_ = 0.0;
    bool is_first_ = true;
};