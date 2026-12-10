#include "nonlinear_model.hpp"

#include <cmath>

std::string NonlinearModel21::name() const {
    return "Model 2.1 — нелинейная модель";
}

NonlinearModel21::NonlinearModel21(double a, double b, double c, double d,
                                   double y_start)
    : a(a), b(b), c(c), d(d), y_start(y_start), y_curr(y_start),
      y_prev(y_start) {}

double NonlinearModel21::step(double u) {
    const double y_next = a * y_curr - b * y_prev * y_prev + c * u +
                          d * std::sin(u_prev);

    y_prev = y_curr;
    y_curr = y_next;
    u_prev = u;

    return y_next;
}

void NonlinearModel21::reset() {
    y_curr = y_start;
    y_prev = y_start;
    u_prev = 0.0;
}

double NonlinearModel21::get_y() const {
    return y_curr;
}

double NonlinearModel21::get_a() const {
    return a;
}

double NonlinearModel21::get_b() const {
    return b;
}

double NonlinearModel21::get_c() const {
    return c;
}

double NonlinearModel21::get_d() const {
    return d;
}
