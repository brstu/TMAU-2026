#include "stability_analyzer.h"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace {

constexpr double kUnitCircleEpsilon = 1.0e-12;

StabilityStatus classifyRoot(double magnitude) {
    if (magnitude < 1.0 - kUnitCircleEpsilon) {
        return StabilityStatus::AsymptoticallyStable;
    }
    if (magnitude <= 1.0 + kUnitCircleEpsilon) {
        return StabilityStatus::MarginallyStable;
    }
    return StabilityStatus::Unstable;
}

}

StabilityReport StabilityAnalyzer::analyzeModel12(double coefficient,
                                                   std::size_t delay) {
    StabilityReport result;
    result.coefficientA = coefficient;
    result.inputDelay = delay;
    result.characteristicRoot = std::complex<double>(coefficient, 0.0);

    if (!std::isfinite(coefficient) || delay == 0) {
        result.status = StabilityStatus::InvalidParameters;
        return result;
    }

    result.status = classifyRoot(std::abs(result.characteristicRoot));
    return result;
}

bool StabilityReport::isAsymptoticallyStable() const {
    return status == StabilityStatus::AsymptoticallyStable;
}

std::string StabilityReport::message() const {
    std::ostringstream text;
    text << std::setprecision(8)
         << "Проверка устойчивости Model 1.2. "
         << "Характеристическое уравнение: z - a = 0; корень z = "
         << characteristicRoot.real() << ". "
         << "Задержка входа k = " << inputDelay
         << " не изменяет положение корня. Критерий асимптотической "
         << "устойчивости: |z| < 1 (|a| < 1). ";

    switch (status) {
    case StabilityStatus::AsymptoticallyStable:
        text << "Условие выполнено: свободная составляющая затухает.";
        break;
    case StabilityStatus::MarginallyStable:
        text << "ПРЕДУПРЕЖДЕНИЕ: |z| = 1. Система находится на границе "
             << "устойчивости и не является асимптотически устойчивой.";
        break;
    case StabilityStatus::Unstable:
        text << "ПРЕДУПРЕЖДЕНИЕ: |z| > 1. Система неустойчива; "
             << "свободная составляющая возрастает.";
        break;
    case StabilityStatus::InvalidParameters:
        text << "ПРЕДУПРЕЖДЕНИЕ: недопустимые параметры анализа устойчивости.";
        break;
    }
    return text.str();
}
