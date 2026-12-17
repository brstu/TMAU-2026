#include "LinearModel18.h"

#include <sstream>

LinearModel18::LinearModel18(double a1, double a2, double b1, double b2)
    : a1_(a1), a2_(a2), b1_(b1), b2_(b2) {}

double LinearModel18::nextY(double yCurr, double yPrev, double u, double uPrev) const {
    return a1_ * yCurr + a2_ * yPrev + b1_ * u + b2_ * uPrev;
}

std::string LinearModel18::title() const {
    return "Линейная модель 1.8";
}

std::vector<double> LinearModel18::characteristicPolynomial() const {
    // z^2 - a1 * z - a2 = 0
    return {1.0, -a1_, -a2_};
}

std::string LinearModel18::characteristicEquation() const {
    std::ostringstream out;
    out << "z^2 - (" << a1_ << ") * z - (" << a2_ << ") = 0";
    return out.str();
}
