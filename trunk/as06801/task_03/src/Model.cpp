/**
 * @file Model.cpp
 * @brief Реализация моделей 1.3, 2.7 и 3.1.
 */

#include "Model.h"

#include <cmath>
#include <stdexcept>

namespace tmau::as06801 {

namespace {

/// @brief Проверяет, что значение является конечным числом.
void requireFinite(double value, const char* name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string("Параметр ") + name + " должен быть конечным числом");
    }
}

}  // namespace

LinearModel13::LinearModel13(double a1, double a2, double b) : a1_(a1), a2_(a2), b_(b) {
    requireFinite(a1, "a1");
    requireFinite(a2, "a2");
    requireFinite(b, "b");
}

double LinearModel13::nextStep(double y, double previousY, double u, double dt) const {
    (void)dt;
    return a1_ * y + a2_ * previousY + b_ * u;
}

std::string LinearModel13::id() const {
    return "1.3";
}

std::string LinearModel13::title() const {
    return "Линейная система второго порядка";
}

RelayModel27::RelayModel27(double a, double b, double epsilon)
    : a_(a), b_(b), epsilon_(epsilon) {
    requireFinite(a, "a");
    requireFinite(b, "b");
    requireFinite(epsilon, "epsilon");
    if (epsilon < 0.0) {
        throw std::invalid_argument("Порог реле epsilon не может быть отрицательным");
    }
}

double RelayModel27::relay(double u, double y, double epsilon) {
    if (u > epsilon) {
        return 1.0;
    }
    if (u < -epsilon) {
        return -1.0;
    }
    return y > 0.0 ? 1.0 : -1.0;
}

double RelayModel27::nextStep(double y, double previousY, double u, double dt) const {
    (void)previousY;
    (void)dt;
    return a_ * y + b_ * relay(u, y, epsilon_);
}

std::string RelayModel27::id() const {
    return "2.7";
}

std::string RelayModel27::title() const {
    return "Реле с гистерезисом";
}

DecayModel31::DecayModel31(double a, double b) : a_(a), b_(b) {
    requireFinite(a, "a");
    requireFinite(b, "b");
    if (a <= 0.0) {
        throw std::invalid_argument("Коэффициент распада a должен быть больше нуля");
    }
}

double DecayModel31::nextStep(double y, double previousY, double u, double dt) const {
    (void)previousY;
    if (dt <= 0.0) {
        throw std::invalid_argument("Шаг интегрирования dt должен быть больше нуля");
    }
    return y + dt * (-a_ * y + b_ * u);
}

std::string DecayModel31::id() const {
    return "3.1";
}

std::string DecayModel31::title() const {
    return "Линейный распад (метод Эйлера)";
}

}  // namespace tmau::as06801
