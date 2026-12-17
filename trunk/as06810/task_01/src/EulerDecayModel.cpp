#include "EulerDecayModel.h"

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

} // namespace

EulerDecayModel::EulerDecayModel(double a, double dt, double initialY)
    : a_(a), dt_(dt), initial_(initialY) {
    requireFinite(a_, "a");
    requireFinite(dt_, "dt");
    requireFinite(initial_, "y0");
    if (dt_ <= 0.0) {
        throw std::invalid_argument("Euler time step must be positive.");
    }
    updateOutput(initial_);
}

double EulerDecayModel::advance(double /*input*/) {
    const double next = output() - a_ * dt_ * output();
    if (!std::isfinite(next)) {
        throw std::overflow_error("Model 3.1 output is not finite.");
    }
    updateOutput(next);
    return next;
}

void EulerDecayModel::reset() {
    updateOutput(initial_);
}

StabilityReport EulerDecayModel::stability() const {
    const double root = 1.0 - a_ * dt_;
    std::ostringstream text;
    text.precision(4);
    text << std::fixed << "Euler root z=1-a*dt=" << root
         << "; |z| must be < 1";
    return {std::fabs(root) < 1.0, text.str()};
}

const char* EulerDecayModel::displayName() const {
    return "Model 3.1 / Euler decay";
}

} // namespace lab01
