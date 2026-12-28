#include "StabilityAnalyzer.h"

#include <cmath>

bool StabilityAnalyzer::isStable(double a) {
    return std::isfinite(a) && std::abs(a) < 1.0;
}
