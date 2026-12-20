#include "NonlinearModel23.h"

#include <stdexcept>

NonlinearModel23::NonlinearModel23(
    double a,
    double b,
    double delta,
    double y0
)
    : a_(a),
      b_(b),
      delta_(delta),
      y0_(y0),
      yTau_(y0) {
    if (delta_ < 0.0) {
        throw std::invalid_argument("Половина ширины зоны нечувствительности delta должна быть >= 0.");
    }
}

double NonlinearModel23::deadzone(double u) const {
    if (u > delta_) {
        return u - delta_;
    }
    if (u < -delta_) {
        return u + delta_;
    }
    return 0.0;
}

double NonlinearModel23::step(double u) {
    const double yNext = a_ * yTau_ + b_ * deadzone(u);
    yTau_ = yNext;
    return yNext;
}

void NonlinearModel23::reset() {
    yTau_ = y0_;
}

std::string NonlinearModel23::name() const {
    return "Модель 2.3";
}

std::string NonlinearModel23::csvName() const {
    return "Model 2.3";
}

std::string NonlinearModel23::equation() const {
    return "y(t+1) = a*y(t) + b*deadzone(u(t))";
}
