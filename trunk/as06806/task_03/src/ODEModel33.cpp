/**
 * @file ODEModel33.cpp
 * @brief Реализация численного интегрирования ОДУ 3.3 методом Эйлера.
 */

#include "ODEModel33.h"

#include <cmath>
#include <sstream>
#include <stdexcept>

namespace {

double validatedDeltaT(double dt) {
    if (!std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("Интервал квантования deltaT должен быть положительным числом.");
    }
    return dt;
}

} // namespace

ODEModel33::ODEModel33(double a, double b, double deltaT, double y0)
    : spec_{a, b, validatedDeltaT(deltaT), y0},
      stateOutput_(y0) {
}

void ODEModel33::reset() {
    stateOutput_ = spec_.initialOutput;
}

double ODEModel33::step(double controlSignal) {
    const double derivative = spec_.gain * controlSignal - spec_.decay * stateOutput_;
    stateOutput_ += spec_.dt * derivative;
    return stateOutput_;
}

std::string ODEModel33::name() const {
    return "Модель 3.3 (ОДУ Эйлера)";
}

std::string ODEModel33::csvName() const {
    return "Model_3_3";
}

std::string ODEModel33::equation() const {
    std::ostringstream text;
    text << "y[k+1] = y[k] + " << spec_.dt << "*(" << spec_.gain
         << "*u[k] - " << spec_.decay << "*y[k])";
    return text.str();
}
