#pragma once

#include <string>
#include <vector>

struct StabilityResult {
    bool isStable;
    std::string message;
    std::vector<double> roots; // модули корней характеристического уравнения
};

class StabilityAnalyzer {
public:
    // Полином z^n + a_{n-1} z^{n-1} + ... + a_0 = 0.
    // coefficients = {a_0, a_1, ..., a_{n-1}}.
    // Поддерживаются степени 1 и 2. Устойчивость: все |z| < 1.
    static StabilityResult analyzeLinear(const std::vector<double>& coefficients);

    // Model 1.4: характеристическое уравнение z - a = 0, корень z = a.
    static StabilityResult analyzeFirstOrder(double a);

    // Model 2.6: линеаризация в нуле -> z^2 + a2 = 0.
    static StabilityResult analyzeSecondOrderNonlinear(double a1, double a2, double b);

    // Model 3.8 (Эйлер): y_{k+1} = (1 - a1*dt)*y_k + ..., корень z = 1 - a1*dt.
    static StabilityResult analyzeEulerLinearized(double a1, double a2, double b, double dt);
};