#include "stability_analyzer.h"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace {
    constexpr double boundaryTolerance = 1e-10;

    StabilityReport analyzeSingleRoot(double a) {
        StabilityReport report;
        if (!std::isfinite(a)) {
            report.status = StabilityStatus::InvalidParameters;
            return report;
        }
        report.roots.emplace_back(a, 0.0);
        report.maxAbsRoot = std::abs(a);

        if (report.maxAbsRoot > 1.0 + boundaryTolerance)
            report.status = StabilityStatus::Unstable;
        else if (std::abs(report.maxAbsRoot - 1.0) <= boundaryTolerance)
            report.status = StabilityStatus::Boundary;
        else
            report.status = StabilityStatus::Stable;
        return report;
    }

    std::string formatNumber(double value) {
        std::ostringstream s;
        s << std::fixed << std::setprecision(4) << value;
        return s.str();
    }
} // namespace

StabilityReport StabilityAnalyzer::analyzeModel12(double a) {
    return analyzeSingleRoot(a);
}

StabilityReport StabilityAnalyzer::analyzeModel27(double a) {
    return analyzeSingleRoot(a);
}

StabilityReport StabilityAnalyzer::analyzeModel35(double b, double dt) {
    StabilityReport report;
    if (!std::isfinite(b) || !std::isfinite(dt) || dt <= 0.0) {
        report.status = StabilityStatus::InvalidParameters;
        return report;
    }
    report.roots.emplace_back(0.0, 0.0);
    report.maxAbsRoot = 0.0;
    report.status = StabilityStatus::Stable;
    return report;
}

bool StabilityReport::isStable() const {
    return status == StabilityStatus::Stable;
}

std::string StabilityReport::message() const {
    std::ostringstream out;
    if (!roots.empty()) {
        out << "Корни характеристического уравнения: ";
        for (std::size_t i = 0; i < roots.size(); ++i) {
            if (i) out << ", ";
            out << "z" << (i + 1) << " = (" << formatNumber(roots[i].real())
                << "," << formatNumber(roots[i].imag()) << ")";
        }
        out << "; max|z| = " << formatNumber(maxAbsRoot) << ". ";
    }
    switch (status) {
    case StabilityStatus::Stable:
        out << "Система асимптотически устойчива (|z| < 1)."; break;
    case StabilityStatus::Boundary:
        out << "ПРЕДУПРЕЖДЕНИЕ: система на границе устойчивости (|z| = 1)."; break;
    case StabilityStatus::Unstable:
        out << "ПРЕДУПРЕЖДЕНИЕ: система неустойчива (|z| > 1)."; break;
    case StabilityStatus::InvalidParameters:
        out << "ПРЕДУПРЕЖДЕНИЕ: заданы недопустимые коэффициенты."; break;
    }
    return out.str();
}