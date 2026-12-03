#include "OdePlant.h"

#include <cmath>
#include <sstream>
#include <stdexcept>

namespace tmau::control {

namespace {

void requireFinite(double value, const char* name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string("OdePlant: parameter '") + name +
                                    "' must be finite");
    }
}

}  // namespace

OdePlant::OdePlant(double a, double b, double sampleTime)
    : a_(a), b_(b), sampleTime_(sampleTime) {
    requireFinite(a_, "a");
    requireFinite(b_, "b");
    requireFinite(sampleTime_, "sampleTime");
    if (!(sampleTime_ > 0.0)) {
        throw std::invalid_argument("OdePlant: sampleTime must be positive");
    }
}

double OdePlant::step(double control) {
    if (!std::isfinite(control)) {
        throw std::invalid_argument("OdePlant: control must be finite");
    }
    const double derivative = -decay() * output_ + b_ * control;
    output_ += sampleTime_ * derivative;
    return output_;
}

void OdePlant::reset() {
    output_ = 0.0;
}

double OdePlant::output() const {
    return output_;
}

PlantKind OdePlant::kind() const {
    return PlantKind::FirstOrderOde;
}

double OdePlant::sampleTime() const {
    return sampleTime_;
}

std::string OdePlant::description() const {
    std::ostringstream out;
    out << "dy/dt = -exp(" << a_ << ")*y + " << b_ << "*u, dt = " << sampleTime_;
    return out.str();
}

double OdePlant::decay() const {
    return std::exp(a_);
}

double OdePlant::pole() const {
    return 1.0 - sampleTime_ * decay();
}

void OdePlant::setState(double value) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("OdePlant: state must be finite");
    }
    output_ = value;
}

}  // namespace tmau::control
