#include "Model2_5.h"

Model2_5::Model2_5(double a_val, double b_val, double y0) : a(a_val), b(b_val), y(y0) {}

double Model2_5::update(double u) {
    
    double sign_u = static_cast<double>(u > 0) - static_cast<double>(u < 0);
    double nonlin = sign_u * (1.0 - std::exp(-std::abs(u)));
    y = a * y + b * nonlin;
    return y;
}

void Model2_5::reset(double start_val) {
    y = start_val;
}