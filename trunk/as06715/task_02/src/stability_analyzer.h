#ifndef STABILITY_ANALYZER_H
#define STABILITY_ANALYZER_H

#include <complex>
#include <string>
#include <vector>

enum class StabilityStatus {
    Stable,
    Boundary,
    Unstable,
    InvalidParameters
};

struct StabilityReport {
    std::vector<std::complex<double>> roots;
    double maxAbsRoot{0.0};
    StabilityStatus status{StabilityStatus::InvalidParameters};

    bool isStable() const;
    std::string message() const;
};

class StabilityAnalyzer {
public:
    static StabilityReport analyzeModel12(double a);
    static StabilityReport analyzeModel27(double a);
    static StabilityReport analyzeModel35(double b, double dt);
};

#endif