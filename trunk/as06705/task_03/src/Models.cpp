#include "Models.hpp"
#include <cmath>

ThirdOrderLinear::ThirdOrderLinear(double a1, double a2, double a3, double b)
    : a1_(a1), a2_(a2), a3_(a3), b_(b) { reset(); }

void ThirdOrderLinear::reset() {
    y0_ = 0.0;
    y1_ = 0.0;
    y2_ = 0.0;
}

double ThirdOrderLinear::step(double control, double disturbance) {
    const double next = a1_*y0_ + a2_*y1_ + a3_*y2_ + b_*(control+disturbance);
    y2_ = y1_;
    y1_ = y0_;
    y0_ = next;
    return y0_;
}

std::string ThirdOrderLinear::name() const { return "Model 1.6 - third-order linear"; }

LogisticMap::LogisticMap(double a, double b, double c, double initial)
    : a_(a), b_(b), c_(c), initial_(initial) { reset(); }

void LogisticMap::reset() { current_=initial_; previous_=0.0; }

double LogisticMap::step(double control, double disturbance) {
    const double u = control + disturbance;
    const double next = a_*current_*(1.0-current_) + b_*u
                      + c_*std::sin(previous_*u);
    previous_=current_;
    current_=next;
    return current_;
}

std::string LogisticMap::name() const { return "Model 2.8 - logistic map"; }

OffsetODE::OffsetODE(double a, double b, double dt, double initial)
    : a_(a), b_(b), dt_(dt), initial_(initial) { reset(); }

void OffsetODE::reset() { y_=initial_; }

double OffsetODE::step(double control, double disturbance) {
    y_ += dt_*(-a_*y_ + b_ + control + disturbance);
    return y_;
}

std::string OffsetODE::name() const { return "Model 3.10 - offset ODE (Euler)"; }