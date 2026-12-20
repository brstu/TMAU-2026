#include "Model1_1.h"

Model1_1::Model1_1(double a_val, double b_val, double y0)
    : a_(a_val), b_(b_val), y_(y0), y0_(y0) {}

void Model1_1::reset() {
    y_ = y0_;
}

double Model1_1::update(double control, double disturbance) {
    const double u = control + disturbance;
    y_ = a_ * y_ + b_ * u;
    return y_;
}