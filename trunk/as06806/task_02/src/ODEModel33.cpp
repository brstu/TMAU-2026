#include "ODEModel33.h"

#include <sstream>
#include <stdexcept>

ODEModel33::ODEModel33(double a, double b, double deltaT, double y0)
    : a_(a),
      b_(b),
      deltaT_(deltaT),
      y0_(y0),
      yTau_(y0) {
    if (deltaT_ <= 0.0) {
        throw std::invalid_argument("Шаг времени deltaT должен быть положительным.");
    }
}

double ODEModel33::step(double u) {
    const double yNext = yTau_ + deltaT_ * (-a_ * yTau_ + b_ * u);
    yTau_ = yNext;
    return yNext;
}

void ODEModel33::reset() {
    yTau_ = y0_;
}

std::string ODEModel33::name() const {
    return "Модель 3.3";
}

std::string ODEModel33::csvName() const {
    return "Model 3.3";
}

std::string ODEModel33::equation() const {
    std::ostringstream os;
    os << "z - (1 - (" << a_ << ")*(" << deltaT_ << ")) = 0";
    return os.str();
}

std::vector<std::complex<double>> ODEModel33::poles() const {
    return {std::complex<double>(1.0 - a_ * deltaT_, 0.0)};
}
