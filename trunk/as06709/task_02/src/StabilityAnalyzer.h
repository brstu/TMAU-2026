#pragma once

class StabilityAnalyzer {
public:
    // Model 1.7: y(k+1) = a*y(k) + ...
    // Characteristic equation: z - a = 0, root z = a.
    // Asymptotic stability requires |z| < 1.
    static bool isStable(double a);
};
