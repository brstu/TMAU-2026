#include "models.hpp"
#include <cmath>

namespace lab {
double Linear::next(double y, double u, double delayed) const {
    return a1 * y + b1 * u + b2 * delayed;
}

double Logarithmic::next(double y, double u) const {
    return a * y * std::cos(y) + b * std::log1p(std::abs(u));
}

double Decay::next(double y, double u) const {
    const double slope = b * u - y * (a1 + a2 * y);
    return y + dt * slope;
}
}
