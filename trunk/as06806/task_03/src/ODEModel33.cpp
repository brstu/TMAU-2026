/**
 * @file ODEModel33.cpp
 * @brief Реализация тепловой модели ОДУ 3.3 методом Эйлера.
 */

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
    return "Модель 3.3 (ОДУ Эйлера)";
}

std::string ODEModel33::csvName() const {
    return "Model_3_3";
}

std::string ODEModel33::equation() const {
    std::ostringstream os;
    os << "y(t+1) = y(t) + " << deltaT_ << "*(-" << a_ << "*y(t) + " << b_ << "*u(t))";
    return os.str();
}
