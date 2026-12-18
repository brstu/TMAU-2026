#include "StabilityAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <stdexcept>

namespace {
constexpr double kBoundaryEpsilon = 1e-12;

std::string formatNumber(double value) {
    std::ostringstream stream;
    stream.precision(6);
    stream << std::fixed << value;
    return stream.str();
}
}

StabilityResult StabilityAnalyzer::analyzePoles(const std::vector<double>& poles) {
    if (poles.empty()) {
        throw std::invalid_argument("Список полюсов пуст: анализ устойчивости невозможен.");
    }

    double maxAbsPole = 0.0;
    for (double pole : poles) {
        if (!std::isfinite(pole)) {
            throw std::invalid_argument("Полюс содержит нечисловое значение (NaN или бесконечность).");
        }
        maxAbsPole = std::max(maxAbsPole, std::abs(pole));
    }

    StabilityResult result;
    result.maxAbsPole = maxAbsPole;

    if (maxAbsPole > 1.0 + kBoundaryEpsilon) {
        result.asymptoticallyStable = false;
        result.marginallyStable = false;
        result.summary = "Система неустойчива: максимальный |z| = " + formatNumber(maxAbsPole) + " > 1.";
    } else if (maxAbsPole >= 1.0 - kBoundaryEpsilon) {
        result.asymptoticallyStable = false;
        result.marginallyStable = true;
        result.summary = "Система на границе устойчивости: |z| = " + formatNumber(maxAbsPole)
                       + ". Свободная составляющая не затухает.";
    } else {
        result.asymptoticallyStable = true;
        result.marginallyStable = false;
        result.summary = "Система асимптотически устойчива: максимальный |z| = "
                       + formatNumber(maxAbsPole) + " < 1.";
    }

    return result;
}

StabilityResult StabilityAnalyzer::analyzeModel12(double a) {
    return analyzePoles({a});
}

std::string StabilityAnalyzer::warningMessage(const StabilityResult& result) {
    if (result.asymptoticallyStable) {
        return "Критерий устойчивости Model 1.2 выполнен: |a| < 1. " + result.summary;
    }
    return "ПРЕДУПРЕЖДЕНИЕ ОБ УСТОЙЧИВОСТИ (Model 1.2): " + result.summary
         + " При |a| >= 1 свободная составляющая не затухает или растёт.";
}
