#include "FrictionPlant.h"

#include <cmath>
#include <sstream>
#include <stdexcept>

namespace tmau::control {

namespace {

void requireFinite(double value, const char* name) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument(std::string("FrictionPlant: parameter '") + name +
                                    "' must be finite");
    }
}

}  // namespace

FrictionPlant::FrictionPlant(double a, double b, double sampleTime)
    : a_(a), b_(b), sampleTime_(sampleTime) {
    requireFinite(a_, "a");
    requireFinite(b_, "b");
    requireFinite(sampleTime_, "sampleTime");
    if (!(sampleTime_ > 0.0)) {
        throw std::invalid_argument("FrictionPlant: sampleTime must be positive");
    }
}

double FrictionPlant::friction(double control) {
    if (!std::isfinite(control)) {
        throw std::invalid_argument("FrictionPlant: control must be finite");
    }
    double sign = 0.0;
    if (control > 0.0) {
        sign = 1.0;
    } else if (control < 0.0) {
        sign = -1.0;
    }
    return sign * (1.0 - std::exp(-std::abs(control)));
}

double FrictionPlant::step(double control) {
    output_ = a_ * output_ + b_ * friction(control);
    return output_;
}

void FrictionPlant::reset() {
    output_ = 0.0;
}

double FrictionPlant::output() const {
    return output_;
}

PlantKind FrictionPlant::kind() const {
    return PlantKind::Friction;
}

double FrictionPlant::sampleTime() const {
    return sampleTime_;
}

std::string FrictionPlant::description() const {
    std::ostringstream out;
    out << "y[k+1] = " << a_ << "*y[k] + " << b_
        << "*sign(u[k])*(1 - exp(-|u[k]|))";
    return out.str();
}

void FrictionPlant::setState(double value) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("FrictionPlant: state must be finite");
    }
    output_ = value;
}

}  // namespace tmau::control
