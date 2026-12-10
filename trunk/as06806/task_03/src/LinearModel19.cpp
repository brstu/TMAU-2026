/**
 * @file LinearModel19.cpp
 * @brief Реализация линейного объекта управления 1.9.
 */

#include "LinearModel19.h"

#include <sstream>

LinearModel19::LinearModel19(
    double a1,
    double a2,
    double a3,
    double b1,
    double y0,
    double yMinus1,
    double yMinus2
)
    : a1_(a1),
      a2_(a2),
      a3_(a3),
      b1_(b1),
      y0_(y0),
      yMinus1Init_(yMinus1),
      yMinus2Init_(yMinus2),
      yTau_(y0),
      yTauMinus1_(yMinus1),
      yTauMinus2_(yMinus2) {
}

double LinearModel19::step(double u) {
    const double yNext =
        a1_ * yTau_
        + a2_ * yTauMinus1_
        + a3_ * yTauMinus2_
        + b1_ * u;

    yTauMinus2_ = yTauMinus1_;
    yTauMinus1_ = yTau_;
    yTau_ = yNext;

    return yNext;
}

void LinearModel19::reset() {
    yTau_ = y0_;
    yTauMinus1_ = yMinus1Init_;
    yTauMinus2_ = yMinus2Init_;
}

std::string LinearModel19::name() const {
    return "Модель 1.9 (линейная)";
}

std::string LinearModel19::csvName() const {
    return "Model_1_9";
}

std::string LinearModel19::equation() const {
    std::ostringstream os;
    os << "y(t+1) = " << a1_ << "*y(t) + " << a2_ << "*y(t-1) + "
       << a3_ << "*y(t-2) + " << b1_ << "*u(t)";
    return os.str();
}
