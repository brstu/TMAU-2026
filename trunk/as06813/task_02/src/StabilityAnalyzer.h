#ifndef STABILITY_ANALYZER_H
#define STABILITY_ANALYZER_H

#include <cmath>
#include <string>

struct StabilityResult {
    bool stable = false;
    double condition1 = 0.0; // 1 - a1 - a2 > 0
    double condition2 = 0.0; // 1 + a1 - a2 > 0
    double condition3 = 0.0; // 1 + a2 > 0
    std::string message;
};

class StabilityAnalyzer {
public:
    // Jury criterion for z^2 - a1*z - a2 = 0.
    static StabilityResult analyzeSecondOrder(double a1, double a2) {
        StabilityResult result;
        if (!std::isfinite(a1) || !std::isfinite(a2)) {
            result.message = "Коэффициенты должны быть конечными числами.";
            return result;
        }
        result.condition1 = 1.0 - a1 - a2;
        result.condition2 = 1.0 + a1 - a2;
        result.condition3 = 1.0 + a2;
        result.stable = result.condition1 > 0.0 &&
                        result.condition2 > 0.0 &&
                        result.condition3 > 0.0;
        result.message = result.stable
            ? "Линейная модель 1.3 устойчива по критерию Жюри."
            : "Предупреждение: линейная модель 1.3 неустойчива или находится на границе устойчивости.";
        return result;
    }
};

#endif
