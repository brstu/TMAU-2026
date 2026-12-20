#include "Model3_9.h"

Model3_9::Model3_9(double b_val, double dt_val, double y0)
    : b_(b_val), dt_(dt_val), y_(y0), y0_(y0) {}

void Model3_9::reset() {
    y_ = y0_;
}

double Model3_9::update(double control, double disturbance) {
    const double u = control + disturbance;
    y_ = y_ + dt_ * b_ * std::tanh(u);
    return y_;
}