#pragma once

/**
 * @brief Позиционный дискретный ПИД-регулятор с anti-windup.
 */
class PIDController {
private:
    double kp_;
    double ki_;
    double kd_;
    double dt_;
    double u_min_;
    double u_max_;
    double integral_ = 0.0;
    double prev_err_ = 0.0;
    bool first_ = true;
    double integral_min_ = -1000.0;
    double integral_max_ = 1000.0;

public:
    explicit PIDController(double p, double i, double d,
                           double dt = 1.0,
                           double min_u = -1000.0,
                           double max_u = 1000.0);

    /// u = PID(target - current)
    double compute(double target, double current);

    void reset();
};