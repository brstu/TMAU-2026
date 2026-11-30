#include "diff_model.hpp"

#include <cmath>

DiffModel35::DiffModel35(double b, double dt, double y_start)
    : b(b), dt(dt), y_start(y_start), y_curr(y_start) {}

double DiffModel35::step(double u) {
    y_curr += dt * b * std::sin(u);
    return y_curr;
}

void DiffModel35::reset() {
    y_curr = y_start;
}

double DiffModel35::get_y() const {
    return y_curr;
}

double DiffModel35::get_b() const {
    return b;
}

double DiffModel35::get_dt() const {
    return dt;
}
