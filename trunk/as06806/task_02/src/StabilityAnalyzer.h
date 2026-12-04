#pragma once

#include <complex>
#include <string>
#include <vector>

#include "Model.h"

enum class StabilityStatus {
    Stable,
    Marginal,
    Unstable,
    NotApplicable
};

struct StabilityReport {
    StabilityStatus status = StabilityStatus::NotApplicable;
    double spectralRadius = 0.0;
    std::vector<std::complex<double>> poles;
    std::string equation;
    std::string summary;

    bool isStable() const {
        return status == StabilityStatus::Stable;
    }

    bool requiresWarning() const {
        return status == StabilityStatus::Marginal || status == StabilityStatus::Unstable;
    }
};

class StabilityAnalyzer {
public:
    static constexpr double kBoundaryEps = 1e-7;

    // Корни приведённого многочлена z^n + c[0]*z^(n-1) + ... + c[n-1] = 0.
    static std::vector<std::complex<double>> polynomialRoots(const std::vector<double>& c);

    // Критерий Джури для кубического полинома z^3 + c2*z^2 + c1*z + c0 = 0.
    static bool juryStableCubic(double c2, double c1, double c0);

    // Универсальный анализ устойчивости любой модели.
    static StabilityReport analyze(const Model& model);

    // Форматирование предупреждения в консоль (пустая строка, если предупреждение не требуется).
    static std::string formatWarning(const StabilityReport& report, const std::string& modelName);
};
