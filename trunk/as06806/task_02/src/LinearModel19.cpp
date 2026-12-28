#include "LinearModel19.h"

#include <sstream>

#include "StabilityAnalyzer.h"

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
    return "Модель 1.9";
}

std::string LinearModel19::csvName() const {
    return "Model 1.9";
}

std::string LinearModel19::equation() const {
    std::ostringstream os;
    os << "z^3 - (" << a1_ << ")z^2 - (" << a2_ << ")z - (" << a3_ << ") = 0";
    return os.str();
}

std::vector<std::complex<double>> LinearModel19::poles() const {
    return StabilityAnalyzer::polynomialRoots({-a1_, -a2_, -a3_});
}
