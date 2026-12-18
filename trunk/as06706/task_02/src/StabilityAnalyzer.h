#pragma once

#include <string>
#include <vector>

/// Результат анализа устойчивости дискретной линейной системы.
struct StabilityResult {
    bool asymptoticallyStable = false;
    bool marginallyStable = false;
    double maxAbsPole = 0.0;
    std::string summary;
};

/// Анализ устойчивости по корням характеристического уравнения на Z-плоскости.
class StabilityAnalyzer {
public:
    /// Проверяет набор полюсов z. Устойчивость требует |z| < 1 для всех корней.
    static StabilityResult analyzePoles(const std::vector<double>& poles);

    /// Характеристическое уравнение Model 1.2: z - a = 0, единственный корень z = a.
    static StabilityResult analyzeModel12(double a);

    /// Формирует предупреждение для вывода в консоль перед началом симуляции.
    static std::string warningMessage(const StabilityResult& result);
};
