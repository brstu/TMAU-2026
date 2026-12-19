#include "pid.h"

#include <algorithm>
#include <cmath>

PIDController::PIDController(const PIDConfig& cfg) : config(cfg) {
    reset();
}

void PIDController::reset() {
    integral = 0.0;
    prevError = 0.0;
    lastOutput = 0.0;
    firstStep = true;
}

double PIDController::compute(double setpoint, double measured) {
    const double error = setpoint - measured;

    const double P = config.Kp * error;
    const double D = firstStep
        ? 0.0
        : config.Kd * (error - prevError) / config.dt;

    double trialIntegral = integral + config.Ki * error * config.dt;
    double trialOutput = P + trialIntegral + D;

    double output;
    if (trialOutput > config.uMax) {
        output = config.uMax;
        // Anti-windup: интегрируем только если ошибка уменьшает насыщение.
        if (error < 0.0) {
            integral = trialIntegral;
        }
    }
    else if (trialOutput < config.uMin) {
        output = config.uMin;
        if (error > 0.0) {
            integral = trialIntegral;
        }
    }
    else {
        output = trialOutput;
        integral = trialIntegral;
    }

    prevError = error;
    lastOutput = output;
    firstStep = false;
    return output;
}