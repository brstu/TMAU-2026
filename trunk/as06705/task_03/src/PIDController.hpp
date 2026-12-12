#pragma once

class PIDController {
public:
    PIDController(double kp, double ki, double kd, double dt,
                  double minOutput=-100.0, double maxOutput=100.0,
                  double minIntegral=-100.0, double maxIntegral=100.0);
    double update(double error);
    void reset();
private:
    double kp_, ki_, kd_, dt_;
    double minOutput_, maxOutput_, minIntegral_, maxIntegral_;
    double integral_=0.0, previousError_=0.0;
    bool first_=true;
};
