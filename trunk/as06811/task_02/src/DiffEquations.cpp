#include "DiffEquations.h"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

Model3_4::Model3_4(double a, double deltaT, double y0)
    : a_(a), deltaT_(deltaT), y0_(y0), y_(y0) {
    if (!std::isfinite(a) || !std::isfinite(deltaT) || !std::isfinite(y0)) {
        throw std::invalid_argument("Параметры модели 3.4 должны быть конечными числами.");
    }
    if (deltaT <= 0.0) {
        throw std::invalid_argument("Шаг времени deltaT должен быть строго положительным.");
    }
}

double Model3_4::nextValue(double) {
    y_ -= deltaT_ * a_ * y_ * y_;
    return y_;
}

void Model3_4::reset() {
    y_ = y0_;
}

std::string Model3_4::formula() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4)
       << "y(tau+1) = y(tau) - " << deltaT_ << "*" << a_ << "*y(tau)^2, y0=" << y0_;
    return os.str();
}
