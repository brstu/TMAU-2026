#pragma once

#include <string>
#include <vector>

struct StabilityResult {
    bool isStable;
    std::string message;
    std::vector<double> roots; 
};

class StabilityAnalyzer {
public:
    static StabilityResult analyzeLinear(const std::vector<double>& coefficients);

    static StabilityResult analyzeFirstOrder(double a);

    static StabilityResult analyzeSecondOrderNonlinear(double a1, double a2, double b);

    static StabilityResult analyzeEulerLinearized(double a1, double a2, double b, double dt);
};