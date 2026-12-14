
#include "StabilityAnalyzer.h"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace {
    constexpr double boundaryTolerance = 1e-10;
}

StabilityReport StabilityAnalyzer::analyzeModel18(double a1, double a2) {
    StabilityReport report;

    if (!std::isfinite(a1) || !std::isfinite(a2)) {
        report.status = StabilityStatus::InvalidParameters;
        return report;
    }

    const std::complex<double> discriminant(a1 * a1 + 4.0 * a2, 0.0);
    const std::complex<double> rootPart = std::sqrt(discriminant);

    report.firstRoot = (a1 + rootPart) / 2.0;
    report.secondRoot = (a1 - rootPart) / 2.0;

    if (!std::isfinite(std::abs(report.firstRoot)) ||
        !std::isfinite(std::abs(report.secondRoot))) {
        report.status = StabilityStatus::InvalidParameters;
        return report;
    }

    const double firstMagnitude = std::abs(report.firstRoot);

    if (const double secondMagnitude = std::abs(report.secondRoot);
        firstMagnitude > 1.0 + boundaryTolerance ||
        secondMagnitude > 1.0 + boundaryTolerance) {
        report.status = StabilityStatus::Unstable;
    }
    else if (std::abs(firstMagnitude - 1.0) <= boundaryTolerance ||
        std::abs(secondMagnitude - 1.0) <= boundaryTolerance) {
        report.status = StabilityStatus::Boundary;
    }
    else {
        report.status = StabilityStatus::Stable;
    }

    return report;
}

bool StabilityReport::isStable() const {
    return status == StabilityStatus::Stable;
}

std::string StabilityReport::message() const {
    std::ostringstream result;
    result << std::fixed << std::setprecision(4);

    result << "Корни характеристического уравнения: z1 = " << firstRoot
        << ", |z1| = " << std::abs(firstRoot)
        << "; z2 = " << secondRoot
        << ", |z2| = " << std::abs(secondRoot) << ". ";

    switch (status) {
    case StabilityStatus::Stable:
        result << "Система асимптотически устойчива: оба корня находятся внутри единичной окружности.";
        break;

    case StabilityStatus::Boundary:
        result << "ПРЕДУПРЕЖДЕНИЕ: система находится на границе устойчивости (|z| = 1).";
        break;

    case StabilityStatus::Unstable:
        result << "ПРЕДУПРЕЖДЕНИЕ: система неустойчива, имеется корень за пределами единичной окружности (|z| > 1).";
        break;

    case StabilityStatus::InvalidParameters:
        result << "ПРЕДУПРЕЖДЕНИЕ: заданы недопустимые коэффициенты.";
        break;
    }

    std::string message = result.str();

    for (char& symbol : message) {
        const unsigned char value = static_cast<unsigned char>(symbol);

        if (value < 32 || value == 127) {
            symbol = ' ';
        }
    }

    return message;
}
