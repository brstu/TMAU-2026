#include "LinearModel11.h"

#include <sstream>

LinearModel11::LinearModel11(double a, double b, double y0)
    : a_(a),
      b_(b),
      y0_(y0),
      yTau_(y0) {
}

double LinearModel11::step(double u) {
    const double yNext = a_ * yTau_ + b_ * u;
    yTau_ = yNext;
    return yNext;
}

void LinearModel11::reset() {
    yTau_ = y0_;
}

std::string LinearModel11::name() const {
    return "Модель 1.1";
}

std::string LinearModel11::csvName() const {
    return "Model 1.1";
}

std::string LinearModel11::equation() const {
    std::ostringstream os;
    os << "z - (" << a_ << ") = 0";
    return os.str();
}

std::vector<std::complex<double>> LinearModel11::poles() const {
    return {std::complex<double>(a_, 0.0)};
}
