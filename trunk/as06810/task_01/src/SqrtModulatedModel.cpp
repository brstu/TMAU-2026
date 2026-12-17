#include "SqrtModulatedModel.h"

#include <cmath>
#include <sstream>
#include <stdexcept>

namespace lab01 {
namespace {

void requireFinite(double value, const char* name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string("Coefficient ") + name + " must be finite.");
    }
}

/** @brief Знаковый квадратный корень: sign(u)*sqrt(|u|). */
double signedSquareRoot(double value) {
    const double magnitude = std::sqrt(std::fabs(value));
    return value < 0.0 ? -magnitude : magnitude;
}

} // namespace

SqrtModulatedModel::SqrtModulatedModel(double a, double b) : a_(a), b_(b) {
    requireFinite(a_, "a");
    requireFinite(b_, "b");
}

double SqrtModulatedModel::advance(double input) {
    const double next = a_ * output() + b_ * signedSquareRoot(input);
    if (!std::isfinite(next)) {
        throw std::overflow_error("Model 2.9 output is not finite.");
    }
    updateOutput(next);
    return next;
}

void SqrtModulatedModel::reset() {
    updateOutput(0.0);
}

StabilityReport SqrtModulatedModel::stability() const {
    std::ostringstream text;
    text.precision(4);
    text << std::fixed << "homogeneous part y(t+1)=a*y(t), root z=a=" << a_
         << "; |a| must be < 1";
    return {std::fabs(a_) < 1.0, text.str()};
}

const char* SqrtModulatedModel::displayName() const {
    return "Model 2.9 / square-root modulation";
}

} // namespace lab01
