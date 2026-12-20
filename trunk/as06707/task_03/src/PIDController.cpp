#include "PIDController.h"
#include <algorithm>
#include <stdexcept>

PIDController::PIDController(double p, double i, double d,
                             double dt,
                             double min_u,
                             double max_u)
    : kp_(p), ki_(i), kd_(d), dt_(dt),
      u_min_(min_u), u_max_(max_u),
      integral_(0.0), prev_err_(0.0), first_(true),
      integral_min_(-1000.0), integral_max_(1000.0) {
    if (dt_ <= 0.0 || u_min_ > u_max_) {
        throw std::invalid_argument("PID: invalid dt or output limits");
    }
}

double PIDController::compute(double target, double current) {
    const double err = target - current;

    const double deriv = first_ ? 0.0 : (err - prev_err_) / dt_;

    double candidate = integral_ + err * dt_;
    candidate = std::clamp(candidate, integral_min_, integral_max_);

    const double raw = kp_ * err + ki_ * candidate + kd_ * deriv;
    const double u = std::clamp(raw, u_min_, u_max_);

    const bool sat_high = (raw > u_max_ && err > 0.0);
    const bool sat_low  = (raw < u_min_ && err < 0.0);

    if (!sat_high && !sat_low) {
        integral_ = candidate;
    }

    prev_err_ = err;
    first_ = false;
    return u;
}

void PIDController::reset() {
    integral_ = 0.0;
    prev_err_ = 0.0;
    first_ = true;
}