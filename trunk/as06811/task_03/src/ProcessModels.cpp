/**
 * @file ProcessModels.cpp
 * @brief Реализация математических моделей объекта управления (вариант 10).
 */

#include "ProcessModels.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace tmau::as06811 {

namespace {

void ensureFiniteValue(double value, const char* label) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string("Неконечное значение параметра ") + label);
    }
}

} // namespace

DiscretePlant110::DiscretePlant110(double a1, double b1, double b2)
    : a1_(a1),
      b1_(b1),
      b2_(b2) {
    ensureFiniteValue(a1, "a1");
    ensureFiniteValue(b1, "b1");
    ensureFiniteValue(b2, "b2");
}

double DiscretePlant110::advance(double controlSignal) {
    ensureFiniteValue(controlSignal, "u");
    const double yNext = a1_ * yCurr_ + b1_ * controlSignal + b2_ * uDelay_[1];
    uDelay_[1] = uDelay_[0];
    uDelay_[0] = controlSignal;
    yCurr_ = yNext;
    return yCurr_;
}

void DiscretePlant110::restart() {
    yCurr_ = 0.0;
    uDelay_.fill(0.0);
}

std::string DiscretePlant110::title() const {
    return "Модель 1.10 (линейная с задержкой)";
}

std::string DiscretePlant110::slug() const {
    return "Model_1_10";
}

std::string DiscretePlant110::describeFormula() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4)
       << "y(t+1) = " << a1_ << "*y(t) + " << b1_ << "*u(t) + " << b2_ << "*u(t-2)";
    return os.str();
}

ClampPlant22::ClampPlant22(double a, double b, double lowerBound, double upperBound)
    : a_(a),
      b_(b),
      lowerBound_(lowerBound),
      upperBound_(upperBound) {
    ensureFiniteValue(a, "a");
    ensureFiniteValue(b, "b");
    ensureFiniteValue(lowerBound, "pMin");
    ensureFiniteValue(upperBound, "pMax");
    if (lowerBound > upperBound) {
        throw std::invalid_argument("Нижняя граница насыщения pMin превышает pMax.");
    }
}

double ClampPlant22::advance(double controlSignal) {
    ensureFiniteValue(controlSignal, "u");
    const double saturatedInput = std::clamp(controlSignal, lowerBound_, upperBound_);
    yCurr_ = a_ * yCurr_ + b_ * saturatedInput;
    return yCurr_;
}

void ClampPlant22::restart() {
    yCurr_ = 0.0;
}

std::string ClampPlant22::title() const {
    return "Модель 2.2 (нелинейная с насыщением)";
}

std::string ClampPlant22::slug() const {
    return "Model_2_2";
}

std::string ClampPlant22::describeFormula() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4)
       << "y(t+1) = " << a_ << "*y(t) + " << b_ << "*sat(u(t), ["
       << lowerBound_ << ", " << upperBound_ << "])";
    return os.str();
}

QuadraticEulerPlant34::QuadraticEulerPlant34(double a, double b, double dt)
    : a_(a),
      b_(b),
      dt_(dt) {
    ensureFiniteValue(a, "a");
    ensureFiniteValue(b, "b");
    ensureFiniteValue(dt, "dt");
    if (dt <= 0.0) {
        throw std::invalid_argument("Шаг интегрирования dt должен быть строго положительным.");
    }
}

double QuadraticEulerPlant34::advance(double controlSignal) {
    ensureFiniteValue(controlSignal, "u");
    yCurr_ += dt_ * (-a_ * yCurr_ * yCurr_ + b_ * controlSignal);
    return yCurr_;
}

void QuadraticEulerPlant34::restart() {
    yCurr_ = 0.0;
}

std::string QuadraticEulerPlant34::title() const {
    return "Модель 3.4 (нелинейное ОДУ Эйлера)";
}

std::string QuadraticEulerPlant34::slug() const {
    return "Model_3_4";
}

std::string QuadraticEulerPlant34::describeFormula() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4)
       << "y(t+1) = y(t) + " << dt_ << "*(-" << a_ << "*y(t)^2 + " << b_ << "*u(t))";
    return os.str();
}

} // namespace tmau::as06811
