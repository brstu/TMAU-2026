#pragma once

#include <complex>
#include <string>
#include <vector>

#include "ModelBase.h"

enum class StabilityState {
    Stable,
    OnBoundary,
    Unstable,
    NotApplicable
};

struct StabilityCheckResult {
    StabilityState state = StabilityState::NotApplicable;
    double maxPoleRadius = 0.0;
    std::vector<std::complex<double>> roots;
    std::string explanation;

    bool isStable() const {
        return state == StabilityState::Stable;
    }

    bool shouldWarn() const {
        return state == StabilityState::OnBoundary || state == StabilityState::Unstable;
    }
};

class StabilityAnalyzer {
public:
    static constexpr double kUnitCircleEps = 1e-7;

    // Проверяет устойчивость линейной дискретной модели на Z-плоскости (|z| < 1).
    static StabilityCheckResult evaluate(const ControlModel& model);

    // Булева проверка для быстрых тестов устойчивости (бросает std::invalid_argument для нелинейных моделей? Нет — возвращает false при |z| >= 1).
    static bool isStable(const ControlModel& model);

    // Формирует консольное предупреждение, если процесс неустойчив или на границе |z| = 1.
    static std::string buildWarning(const StabilityCheckResult& result, const std::string& modelTitle);
};
