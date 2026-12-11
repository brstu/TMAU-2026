#include "Model3_9.h"

Model3_9::Model3_9(double b_val, double y0) : b(b_val), y(y0) {}

double Model3_9::update(double u) {
    y = y + b * std::tanh(u); // dt = 1
    return y;
}

void Model3_9::reset(double start_val) {
    y = start_val;
}