#include "LinearPlant.h"

#include <cmath>
#include <sstream>
#include <stdexcept>

namespace tmau::control {

namespace {

void requireFinite(double value, const char* name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string("LinearPlant: parameter '") + name +
                                    "' must be finite");
    }
}

}  // namespace

LinearPlant::LinearPlant(double a1, double a2, double b, double sampleTime)
    : a1_(a1), a2_(a2), b_(b), sampleTime_(sampleTime) {
    requireFinite(a1_, "a1");
    requireFinite(a2_, "a2");
    requireFinite(b_, "b");
    requireFinite(sampleTime_, "sampleTime");
    if (!(sampleTime_ > 0.0)) {
        throw std::invalid_argument("LinearPlant: sampleTime must be positive");
    }
}

double LinearPlant::step(double control) {
    if (!std::isfinite(control)) {
        throw std::invalid_argument("LinearPlant: control must be finite");
    }
    const double next = a1_ * current_ + a2_ * previous_ + b_ * control;
    previous_ = current_;
    current_ = next;
    return current_;
}

void LinearPlant::reset() {
    current_ = 0.0;
    previous_ = 0.0;
}

double LinearPlant::output() const {
    return current_;
}

PlantKind LinearPlant::kind() const {
    return PlantKind::LinearSecondOrder;
}

double LinearPlant::sampleTime() const {
    return sampleTime_;
}

std::string LinearPlant::description() const {
    std::ostringstream out;
    out << "y[k+1] = " << a1_ << "*y[k] + " << a2_ << "*y[k-1] + " << b_ << "*u[k]";
    return out.str();
}

std::pair<double, double> LinearPlant::poles() const {
    const double discriminant = a1_ * a1_ + 4.0 * a2_;
    if (discriminant >= 0.0) {
        const double root = std::sqrt(discriminant);
        return {0.5 * (a1_ + root), 0.5 * (a1_ - root)};
    }
    // Для комплексных корней возвращаем вещественную часть пары.
    const double real = 0.5 * a1_;
    return {real, real};
}

void LinearPlant::setState(double current, double previous) {
    if (!std::isfinite(current) || !std::isfinite(previous)) {
        throw std::invalid_argument("LinearPlant: state must be finite");
    }
    current_ = current;
    previous_ = previous;
}

}  // namespace tmau::control
