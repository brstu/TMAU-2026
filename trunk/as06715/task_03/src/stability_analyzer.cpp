#include "stability_analyzer.h"
#include <cmath>
#include <iomanip>
#include <sstream>

namespace {
    constexpr double boundaryTolerance = 1e-10;

    StabilityReport analyzeSingleRoot(double a) {
        StabilityReport r;
        if (!std::isfinite(a)) { r.status = StabilityStatus::InvalidParameters; return r; }
        r.roots.emplace_back(a, 0.0);
        r.maxAbsRoot = std::abs(a);
        if (r.maxAbsRoot > 1.0 + boundaryTolerance) r.status = StabilityStatus::Unstable;
        else if (std::abs(r.maxAbsRoot - 1.0) <= boundaryTolerance) r.status = StabilityStatus::Boundary;
        else r.status = StabilityStatus::Stable;
        return r;
    }

    std::string fmt(double v) {
        std::ostringstream s;
        s << std::fixed << std::setprecision(4) << v;
        return s.str();
    }
}

StabilityReport StabilityAnalyzer::analyzeModel12(double a) { return analyzeSingleRoot(a); }
StabilityReport StabilityAnalyzer::analyzeModel27(double a) { return analyzeSingleRoot(a); }

StabilityReport StabilityAnalyzer::analyzeModel35(double b, double dt) {
    StabilityReport r;
    if (!std::isfinite(b) || !std::isfinite(dt) || dt <= 0.0) {
        r.status = StabilityStatus::InvalidParameters;
        return r;
    }
    r.roots.emplace_back(0.0, 0.0);
    r.maxAbsRoot = 0.0;
    r.status = StabilityStatus::Stable;
    return r;
}

bool StabilityReport::isStable() const { return status == StabilityStatus::Stable; }

std::string StabilityReport::message() const {
    std::ostringstream out;
    if (!roots.empty()) {
        out << "Корни: ";
        for (std::size_t i = 0; i < roots.size(); ++i) {
            if (i) out << ", ";
            out << "z" << (i + 1) << " = (" << fmt(roots[i].real()) << ","
                << fmt(roots[i].imag()) << ")";
        }
        out << "; max|z| = " << fmt(maxAbsRoot) << ". ";
    }
    switch (status) {
    case StabilityStatus::Stable:   out << "Система асимптотически устойчива."; break;
    case StabilityStatus::Boundary: out << "ПРЕДУПРЕЖДЕНИЕ: граница устойчивости."; break;
    case StabilityStatus::Unstable: out << "ПРЕДУПРЕЖДЕНИЕ: система неустойчива."; break;
    case StabilityStatus::InvalidParameters: out << "ПРЕДУПРЕЖДЕНИЕ: недопустимые параметры."; break;
    }
    return out.str();
}