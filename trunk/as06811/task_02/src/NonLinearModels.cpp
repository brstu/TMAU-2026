#include "NonLinearModels.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
void requireFinite(double v, const char* name) {
    if (!std::isfinite(v)) {
        throw std::invalid_argument(std::string("Параметр ") + name + " должен быть конечным числом.");
    }
}
}  // namespace

Model2_2::Model2_2(double a, double b, double uMin, double uMax)
    : a_(a), b_(b), uMin_(uMin), uMax_(uMax) {
    requireFinite(a, "a");
    requireFinite(b, "b");
    requireFinite(uMin, "Umin");
    requireFinite(uMax, "Umax");
    if (uMax < uMin) {
        throw std::invalid_argument("Umax не может быть меньше Umin.");
    }
}

double Model2_2::clampInput(double u) const {
    return std::clamp(u, uMin_, uMax_);
}

double Model2_2::nextValue(double u) {
    y_ = a_ * y_ + b_ * clampInput(u);
    return y_;
}

void Model2_2::reset() {
    y_ = 0.0;
}

std::string Model2_2::formula() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4)
       << "y(tau+1) = " << a_ << "*y(tau) + " << b_ << "*sat(u(tau), [" << uMin_ << ", " << uMax_ << "])";
    return os.str();
}

Model2_3::Model2_3(double a, double b, double delta)
    : a_(a), b_(b), delta_(delta) {
    requireFinite(a, "a");
    requireFinite(b, "b");
    requireFinite(delta, "delta");
    if (delta < 0.0) {
        throw std::invalid_argument("Порог delta не может быть отрицательным.");
    }
}

double Model2_3::applyDeadZone(double u) const {
    if (u > delta_) {
        return u - delta_;
    }
    if (u < -delta_) {
        return u + delta_;
    }
    return 0.0;
}

double Model2_3::nextValue(double u) {
    y_ = a_ * y_ + b_ * applyDeadZone(u);
    return y_;
}

void Model2_3::reset() {
    y_ = 0.0;
}

std::string Model2_3::formula() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4)
       << "y(tau+1) = " << a_ << "*y(tau) + " << b_ << "*deadzone(u(tau), " << delta_ << ")";
    return os.str();
}
