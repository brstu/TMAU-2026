#pragma once

/**
 * @brief 
 */
class PIDController {
private:
    double kp_;
    double ki_;
    double kd_;
    double dt_;
    double u_min_;
    double u_max_;
    double integral_;
    double prev_err_;
    bool first_;
    double integral_min_;
    double integral_max_;

public:
    explicit PIDController(double p, double i, double d,
                           double dt = 1.0,
                           double min_u = -1000.0,
                           double max_u = 1000.0);

    /// u = PID(target - current)
    double compute(double target, double current);

    void reset();
};