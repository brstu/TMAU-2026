/**
 * @file StabilityAnalyzer.cpp
 * @brief Аналитическое вычисление корней и подготовка текстового результата.
 */


#include "StabilityAnalyzer.h"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace {
    // Допуск исключает ошибочную классификацию корня из-за округления double.
    constexpr double boundaryTolerance = 1e-10;
}

StabilityReport StabilityAnalyzer::analyzeModel18(double a1, double a2) {
    StabilityReport report;

    if (!std::isfinite(a1) || !std::isfinite(a2)) {
        report.status = StabilityStatus::InvalidParameters;
        return report;
    }

    // Комплексная арифметика сохраняет сопряжённые корни при отрицательном дискриминанте.
    const std::complex<double> discriminant(a1 * a1 + 4.0 * a2, 0.0);
    const std::complex<double> rootPart = std::sqrt(discriminant);

    // Решение характеристического уравнения через квадратный корень дискриминанта.
    report.firstRoot = (a1 + rootPart) / 2.0;
    report.secondRoot = (a1 - rootPart) / 2.0;

    if (!std::isfinite(std::abs(report.firstRoot)) ||
        !std::isfinite(std::abs(report.secondRoot))) {
        report.status = StabilityStatus::InvalidParameters;
        return report;
    }

    // Для дискретной системы анализируются модули, а не только действительные части корней.
    const double firstMagnitude = std::abs(report.firstRoot);

    if (const double secondMagnitude = std::abs(report.secondRoot);
        firstMagnitude > 1.0 + boundaryTolerance ||
        secondMagnitude > 1.0 + boundaryTolerance) {
        report.status = StabilityStatus::Unstable;
    }
    else if (std::abs(firstMagnitude - 1.0) <= boundaryTolerance ||
        std::abs(std::abs(report.secondRoot) - 1.0) <= boundaryTolerance) {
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
    // Управляющие символы не должны нарушать читаемость строки диагностического сообщения.
    const auto sanitize = [](std::string value) {
        for (char& symbol : value) {
            const auto character = static_cast<unsigned char>(symbol);

            if (character < 32 || character == 127) {
                symbol = ' ';
            }
        }

        return value;
        };

    const auto formatNumber = [&sanitize](double value) {
        std::ostringstream stream;
        stream << std::fixed << std::setprecision(4) << value;
        return sanitize(stream.str());
        };

    const auto formatRoot = [&sanitize, &formatNumber](
        const std::complex<double>& root) {
            return sanitize(
                "(" + formatNumber(root.real()) + "," +
                formatNumber(root.imag()) + ")"
            );
        };

    std::ostringstream result;

    result << "Корни характеристического уравнения: z1 = "
        << formatRoot(firstRoot)
        << ", |z1| = " << formatNumber(std::abs(firstRoot))
        << "; z2 = " << formatRoot(secondRoot)
        << ", |z2| = " << formatNumber(std::abs(secondRoot))
        << ". ";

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

    return result.str();
}
