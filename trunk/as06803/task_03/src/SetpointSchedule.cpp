#include "SetpointSchedule.h"
#include <cmath>
#include <iterator>
#include <stdexcept>

SetpointSchedule::SetpointSchedule(double initial) {
    if (!std::isfinite(initial)) {
        throw std::invalid_argument("Invalid initial target");
    }
    targets.emplace(0, initial);
}

void SetpointSchedule::addChange(int step, double target) {
    if (step <= 0 || !std::isfinite(target)) {
        throw std::invalid_argument("Invalid target or step");
    }
    if (!targets.emplace(step, target).second) {
        throw std::invalid_argument("Duplicate step");
    }
}

double SetpointSchedule::at(int step) const {
    if (step < 0 || targets.empty()) {
        throw std::invalid_argument("No target for this step");
    }
    return std::prev(targets.upper_bound(step))->second;
}

int SetpointSchedule::lastChange() const {
    return targets.empty() ? 0 : targets.rbegin()->first;
}
