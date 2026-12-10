#include "linear_model.hpp"

std::string LinearModel17::name() const {
    return "Model 1.7 — линейная модель";
}

LinearModel17::LinearModel17(double a, double b1, double b2, double b3,
                             double y_start)
    : a(a), b1(b1), b2(b2), b3(b3), y_start(y_start), y_curr(y_start) {}

double LinearModel17::step(double u) {
    const double y_next =
        a * y_curr + b1 * u + b2 * u_prev1 + b3 * u_prev2;

    u_prev2 = u_prev1;
    u_prev1 = u;
    y_curr = y_next;

    return y_next;
}

void LinearModel17::reset() {
    y_curr = y_start;
    u_prev1 = 0.0;
    u_prev2 = 0.0;
}

double LinearModel17::get_y() const {
    return y_curr;
}

double LinearModel17::get_a() const {
    return a;
}

double LinearModel17::get_b1() const {
    return b1;
}

double LinearModel17::get_b2() const {
    return b2;
}

double LinearModel17::get_b3() const {
    return b3;
}
