#include "pid.hpp"

#include <algorithm>
#include <stdexcept>

namespace {

// tuned coefficients (see doc/readme.md)
// Model 1.6
constexpr double KP1 = 0.7;
constexpr double KI1 = 0.1;
constexpr double KD1 = 0.05;
// Model 2.10
constexpr double KP2 = 0.04;
constexpr double KI2 = 0.03;
constexpr double KD2 = 0.0;
// Model 3.4
constexpr double KP3 = 1.0;
constexpr double KI3 = 5.0;
constexpr double KD3 = 0.0;

}  // namespace


PidGains defaultGains(int modelChoice) {
    switch (modelChoice) {
        case 1: return {KP1, KI1, KD1};
        case 2: return {KP2, KI2, KD2};
        default: return {KP3, KI3, KD3};
    }
}

PidController::PidController(const PidGains& gains, double dt, double uMin, double uMax)
    : gains_(gains), dt_(dt), uMin_(uMin), uMax_(uMax) {
    if (!(dt > 0.0)) {
        throw std::invalid_argument("PidController: dt must be positive");
    }
    if (uMin > uMax) {
        throw std::invalid_argument("PidController: uMin must not exceed uMax");
    }
}

double PidController::update(double error) {
    const double delta = gains_.kp * (error - e1_)
                       + gains_.ki * error * dt_
                       + gains_.kd / dt_ * (error - 2.0 * e1_ + e2_);

    u_ = std::clamp(u_ + delta, uMin_, uMax_);
    e2_ = e1_;
    e1_ = error;

    return u_;
}

void PidController::reset() {
    u_ = 0.0;
    e1_ = 0.0;
    e2_ = 0.0;
}
