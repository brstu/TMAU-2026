#include "NonlinearModel22.h"

#include <stdexcept>

NonlinearModel22::NonlinearModel22(
    double a,
    double b,
    double uMin,
    double uMax,
    double y0
)
    : a_(a),
      b_(b),
      uMin_(uMin),
      uMax_(uMax),
      y0_(y0),
      yTau_(y0) {
    if (uMin_ > uMax_) {
        throw std::invalid_argument("Нижний предел Umin не может превышать Umax.");
    }
}

double NonlinearModel22::saturate(double u) const {
    if (u > uMax_) {
        return uMax_;
    }
    if (u < uMin_) {
        return uMin_;
    }
    return u;
}

double NonlinearModel22::step(double u) {
    const double yNext = a_ * yTau_ + b_ * saturate(u);
    yTau_ = yNext;
    return yNext;
}

void NonlinearModel22::reset() {
    yTau_ = y0_;
}

std::string NonlinearModel22::name() const {
    return "Модель 2.2";
}

std::string NonlinearModel22::csvName() const {
    return "Model 2.2";
}

std::string NonlinearModel22::equation() const {
    return "y(t+1) = a*y(t) + b*sat(u(t))";
}
