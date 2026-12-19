#include "ToleranceMonitor.h"
#include <cmath>
#include <stdexcept>

ToleranceMonitor::ToleranceMonitor(double tolerance, int requiredSteps)
    : limit(tolerance), required(requiredSteps) {
    if (!std::isfinite(limit) || limit <= 0.0 || required <= 0) {
        throw std::invalid_argument("Invalid tolerance monitor settings");
    }
}

bool ToleranceMonitor::observe(double error) {
    if (!std::isfinite(error) || std::abs(error) > limit) {
        count = 0;
    } else if (count < required) {
        ++count;
    }
    return count == required;
}
