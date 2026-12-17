#include "Model1_1.h"

Model1_1::Model1_1(double a_val, double b_val, double y0) : a(a_val), b(b_val), y(y0) {}

double Model1_1::update(double u) {
    y = a * y + b * u;
    return y;
}

void Model1_1::reset(double start_val) {
    y = start_val;
}