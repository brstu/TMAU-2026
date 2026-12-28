#include "LinearModels.h"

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

Model1_10::Model1_10(double a1, double b1, double b2)
    : a1_(a1), b1_(b1), b2_(b2) {
    requireFinite(a1, "a1");
    requireFinite(b1, "b1");
    requireFinite(b2, "b2");
}

double Model1_10::nextValue(double u) {
    const double yNext = a1_ * y_ + b1_ * u + b2_ * uPrev2_;
    uPrev2_ = uPrev1_;
    uPrev1_ = u;
    y_ = yNext;
    return yNext;
}

void Model1_10::reset() {
    y_ = 0.0;
    uPrev1_ = 0.0;
    uPrev2_ = 0.0;
}

std::string Model1_10::formula() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4)
       << "y(tau+1) = " << a1_ << "*y(tau) + " << b1_ << "*u(tau) + " << b2_ << "*u(tau-2)";
    return os.str();
}

std::vector<std::complex<double>> Model1_10::characteristicRoots() const {
    return {std::complex<double>(a1_, 0.0)};
}

Model1_1::Model1_1(double a, double b)
    : a_(a), b_(b) {
    requireFinite(a, "a");
    requireFinite(b, "b");
}

double Model1_1::nextValue(double u) {
    y_ = a_ * y_ + b_ * u;
    return y_;
}

void Model1_1::reset() {
    y_ = 0.0;
}

std::string Model1_1::formula() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4)
       << "y(tau+1) = " << a_ << "*y(tau) + " << b_ << "*u(tau)";
    return os.str();
}

std::vector<std::complex<double>> Model1_1::characteristicRoots() const {
    return {std::complex<double>(a_, 0.0)};
}
