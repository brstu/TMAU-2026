#include "Model2_5.h"

Model2_5::Model2_5(double a_val, double b_val, double y0)
    : a_(a_val), b_(b_val), y_(y0), y0_(y0) {}

void Model2_5::reset() {
    y_ = y0_;
}

double Model2_5::update(double control, double disturbance) {
    const double u = control + disturbance;
    const double sign_u = static_cast<double>(u > 0.0) - static_cast<double>(u < 0.0);
    const double nonlin = sign_u * (1.0 - std::exp(-std::abs(u)));
    y_ = a_ * y_ + b_ * nonlin;
    return y_;
}