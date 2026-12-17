#pragma once

class PIDController {
private:
    double kp;
    double ki;
    double kd;
    double dt;
    double u_min;
    double u_max;
    double integral = 0.0;  
    double prev_err = 0.0;  

public:
    explicit PIDController(double p, double i, double d, double step = 1.0, double min_u = -1000.0, double max_u = 1000.0);
    double compute(double target, double current);
    void reset();
};