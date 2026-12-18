#include "PidController.h"

#include <algorithm>
#include <stdexcept>

PidController::PidController(const PidParams& params) : p(params) {
    if (!(p.dt > 0.0)) {
        throw std::invalid_argument("PidController: dt must be positive");
    }
    if (p.uMin > p.uMax) {
        throw std::invalid_argument("PidController: uMin must not exceed uMax");
    }
    reset();
}

double PidController::clampOutput(double u) const {
    return std::min(std::max(u, p.uMin), p.uMax);
}

void PidController::reset() {
    u_prev = clampOutput(0.0);
    e_prev1 = 0.0;
    e_prev2 = 0.0;
}

double PidController::compute(double error) {
    const double deltaU =
        p.kp * (error - e_prev1) +
        p.ki * error * p.dt +
        (p.kd / p.dt) * (error - 2.0 * e_prev1 + e_prev2);

    // Ограничение до запоминания u — это и есть anti-windup
    u_prev = clampOutput(u_prev + deltaU);

    e_prev2 = e_prev1;
    e_prev1 = error;
    return u_prev;
}
