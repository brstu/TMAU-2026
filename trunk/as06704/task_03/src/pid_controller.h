
#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

/** @brief Параметры дискретного ПИД-регулятора. */
struct PidParameters {
    double kp = 1.0;
    double ki = 0.1;
    double kd = 0.0;
    double minimum = 0.0;
    double maximum = 100.0;
};

/** @brief Дискретный ПИД-регулятор с ограничением интегральной составляющей. */
class PidController {
public:
    explicit PidController(const PidParameters& parameters);

    double calculate(double setpoint, double measured, double dt);
    void reset();

private:
    PidParameters parameters_;
    double integral_ = 0.0;
    double previousError_ = 0.0;
    double previousPreviousError_ = 0.0;
    double previousOutput_ = 0.0;
    bool initialized_ = false;
};

#endif
