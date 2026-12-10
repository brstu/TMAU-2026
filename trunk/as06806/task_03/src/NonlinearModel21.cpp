/**
 * @file NonlinearModel21.cpp
 * @brief Реализация нелинейного объекта управления 2.1.
 */

#include "NonlinearModel21.h"

#include <cmath>

NonlinearModel21::NonlinearModel21(
    double a,
    double b,
    double c,
    double d,
    double y0,
    double yMinus1,
    double uMinus1
)
    : a_(a),
      b_(b),
      c_(c),
      d_(d),
      y0_(y0),
      yMinus1Init_(yMinus1),
      uMinus1Init_(uMinus1),
      yTau_(y0),
      yTauMinus1_(yMinus1),
      uTauMinus1_(uMinus1) {
}

double NonlinearModel21::step(double u) {
    const double yNext =
        a_ * yTau_
        - b_ * yTauMinus1_ * yTauMinus1_
        + c_ * u
        + d_ * std::sin(uTauMinus1_);

    yTauMinus1_ = yTau_;
    yTau_ = yNext;
    uTauMinus1_ = u;

    return yNext;
}

void NonlinearModel21::reset() {
    yTau_ = y0_;
    yTauMinus1_ = yMinus1Init_;
    uTauMinus1_ = uMinus1Init_;
}

std::string NonlinearModel21::name() const {
    return "Модель 2.1 (нелинейная)";
}

std::string NonlinearModel21::csvName() const {
    return "Model_2_1";
}

std::string NonlinearModel21::equation() const {
    return "y(t+1) = a*y(t) - b*y(t-1)^2 + c*u(t) + d*sin(u(t-1))";
}
