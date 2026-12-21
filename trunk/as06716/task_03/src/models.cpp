#include "models.hpp"

#include <cmath>

namespace {

constexpr const char* NAME_LINEAR = "Model 1.6";
constexpr const char* NAME_NONLINEAR = "Model 2.10";
constexpr const char* NAME_DIFF = "Model 3.4";

}  // namespace


// ---------- Model 1.6 ----------

LinearModel16::LinearModel16(double a1, double a2, double a3, double b)
    : a1_(a1), a2_(a2), a3_(a3), b_(b) {}

double LinearModel16::step(double u) {
    const double next = a1_ * history_[0] + a2_ * history_[1] + a3_ * history_[2] + b_ * u;
    history_ = {next, history_[0], history_[1]};

    return history_[0];
}

double LinearModel16::output() const {
    return history_[0];
}

std::string LinearModel16::name() const {
    return NAME_LINEAR;
}


// ---------- Model 2.10 ----------

NonlinearModel210::NonlinearModel210(double a, double b) : a_(a), b_(b) {}

double NonlinearModel210::step(double u) {
    const double cube = std::pow(u, 3);
    y_ = a_ * std::tanh(y_) + b_ * cube;

    return y_;
}

double NonlinearModel210::output() const {
    return y_;
}

std::string NonlinearModel210::name() const {
    return NAME_NONLINEAR;
}


// ---------- Model 3.4 ----------

DiffModel34::DiffModel34(double a, double dt, double y0) : a_(a), dt_(dt), y_(y0) {}

double DiffModel34::step(double u) {
    const double derivative = u - a_ * y_ * y_;
    y_ = y_ + dt_ * derivative;

    return y_;
}

double DiffModel34::output() const {
    return y_;
}

std::string DiffModel34::name() const {
    return NAME_DIFF;
}

double DiffModel34::sampleTime() const {
    return dt_;
}
