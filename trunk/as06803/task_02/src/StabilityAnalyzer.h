#ifndef STABILITY_ANALYZER_H
#define STABILITY_ANALYZER_H

#include <complex>
#include <string>

enum class StabilityStatus {
    Stable,
    Boundary,
    Unstable,
    InvalidParameters
};

struct StabilityReport {
    std::complex<double> firstRoot{};
    std::complex<double> secondRoot{};
    StabilityStatus status{StabilityStatus::InvalidParameters};

    bool isStable() const;
    std::string message() const;
};

class StabilityAnalyzer {
public:
    // Характеристическое уравнение Model 1.8: z^2 - a1*z - a2 = 0.
    static StabilityReport analyzeModel18(double a1, double a2);
};

#endif
