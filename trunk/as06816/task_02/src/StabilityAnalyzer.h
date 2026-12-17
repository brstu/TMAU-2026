#pragma once
#include <cmath>
#include <complex>
#include <ostream>
namespace StabilityAnalyzer {
inline std::complex<double> root(double a) { return {a, 0.0}; }
inline bool isStable(double a) { return std::isfinite(a) && std::abs(root(a)) < 1.0; }
inline bool checkAndWarn(double a, std::ostream& out) {
    if (isStable(a)) return true;
    out << "Предупреждение: модель не является асимптотически устойчивой; |z| = " << std::abs(root(a)) << "\n";
    return false;
}
}
