#pragma once

#include <complex>
#include <string>
#include <vector>

// Результат анализа устойчивости дискретной системы по корням
// характеристического уравнения на Z-плоскости.
enum class StabilityStatus
{
    Stable,   // все корни лежат внутри единичной окружности: |z| < 1
    Marginal, // хотя бы один корень на окружности: |z| = 1
    Unstable  // есть корень снаружи окружности: |z| > 1
};

struct StabilityResult
{
    StabilityStatus status = StabilityStatus::Stable;
    std::vector<std::complex<double>> roots;
    double maxMagnitude = 0.0;

    bool isStable() const { return status == StabilityStatus::Stable; }
    bool isUnstable() const { return status == StabilityStatus::Unstable; }
};

// Классифицирует набор корней по критерию |z| < 1.
// tolerance задаёт допуск сравнения модуля с единицей.
StabilityResult analyzeRoots(const std::vector<std::complex<double>>& roots,
                             double tolerance = 1e-9);

// Возвращает текст предупреждения для консоли.
// Для устойчивой системы возвращает пустую строку.
std::string stabilityWarning(const StabilityResult& result);
