#include "MemoryInputModel.h"

#include <cmath>
#include <sstream>
#include <stdexcept>

namespace lab01 {
namespace {

/** @brief Проверить, что коэффициент является конечным числом. */
void requireFinite(double value, const char* name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string("Coefficient ") + name + " must be finite.");
    }
}

} // namespace

MemoryInputModel::MemoryInputModel(double a, double b1, double b2, double b3)
    : a_(a), b1_(b1), b2_(b2), b3_(b3) {
    requireFinite(a_, "a");
    requireFinite(b1_, "b1");
    requireFinite(b2_, "b2");
    requireFinite(b3_, "b3");
}

double MemoryInputModel::advance(double input) {
    const double next = a_ * output() + b1_ * input +
                        b2_ * previousInput1_ + b3_ * previousInput2_;
    if (!std::isfinite(next)) {
        throw std::overflow_error("Model 1.7 output is not finite.");
    }

    // Сначала сдвигаем историю, затем сохраняем новый выход.
    previousInput2_ = previousInput1_;
    previousInput1_ = input;
    updateOutput(next);
    return next;
}

void MemoryInputModel::reset() {
    updateOutput(0.0);
    previousInput1_ = 0.0;
    previousInput2_ = 0.0;
}

StabilityReport MemoryInputModel::stability() const {
    std::ostringstream text;
    text.precision(4);
    text << std::fixed
         << "W(z) = (b1*z^2 + b2*z + b3) / (z^2*(z - a)); poles: z=0 (twice), "
         << "z=a=" << a_ << "; |a| must be < 1";
    return {std::fabs(a_) < 1.0, text.str()};
}

const char* MemoryInputModel::displayName() const {
    return "Model 1.7 / linear input memory";
}

} // namespace lab01
