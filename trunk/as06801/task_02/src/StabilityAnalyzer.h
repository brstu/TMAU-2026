#pragma once
// Анализ устойчивости линейных дискретных моделей на Z-плоскости.
//
// Для модели y_{τ+1} = c[0]*y_τ + c[1]*y_{τ-1} + ... + (члены с входом u) вход на устойчивость
// не влияет. Характеристическое уравнение (m = c.size()):
//     z^m - c[0]*z^(m-1) - ... - c[m-1] = 0.
// Система асимптотически устойчива, если все корни лежат строго внутри единичной окружности.
#include <complex>
#include <string>
#include <vector>

enum class StabilityStatus { Stable, Boundary, Unstable };

struct StabilityReport {
    std::vector<std::complex<double>> roots;
    double spectralRadius = 0.0;  // максимальный модуль корня
    StabilityStatus status = StabilityStatus::Stable;

    // Устойчивой считается только система, у которой все |z| < 1.
    bool isStable() const { return status == StabilityStatus::Stable; }

    // Корни характеристического уравнения и вывод об устойчивости одной строкой.
    std::string message() const;
};

class StabilityAnalyzer {
public:
    // Допуск при сравнении модуля корня с единицей.
    static constexpr double kTolerance = 1e-9;

    // feedback[j] — коэффициент при y_{τ-j}; при нечисловых коэффициентах бросает invalid_argument.
    static StabilityReport analyze(const std::vector<double>& feedback);
};
