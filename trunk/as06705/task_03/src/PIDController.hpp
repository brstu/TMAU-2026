#pragma once

class PIDController {
public:
    explicit PIDController(double kp, double ki, double kd, double dt,
                            double minOutput = -100.0, double maxOutput = 100.0);
    double update(double error);
    void reset();
private:
    double kp_;
    double ki_;
    double kd_;
    double dt_;
    double minOutput_;
    double maxOutput_;
    double minIntegral_ = -100.0;
    double maxIntegral_ = 100.0;
    double integral_ = 0.0;
    double previousError_ = 0.0;
    bool first_ = true;
};
