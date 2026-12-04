#include "StabilityAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace {

/// Значение полинома в точке z (схема Горнера).
std::complex<double> evaluate(const std::vector<double>& coefficients, std::complex<double> z) {
    std::complex<double> value(0.0, 0.0);
    for (const double coefficient : coefficients) {
        value = value * z + coefficient;
    }
    return value;
}

/// Удалить ведущие нулевые коэффициенты, чтобы корректно определить степень.
void dropLeadingZeros(std::vector<double>& coefficients) {
    auto first = coefficients.begin();
    while (first != coefficients.end() && std::abs(*first) < 1e-12) {
        ++first;
    }
    coefficients.erase(coefficients.begin(), first);
}

/// Произведение (z_i - z_j) по всем j != i с защитой от деления на ноль.
std::complex<double> denominatorAt(const std::vector<std::complex<double>>& roots,
                                   std::size_t index) {
    std::complex<double> denominator(1.0, 0.0);
    for (std::size_t j = 0; j < roots.size(); ++j) {
        if (j != index) {
            denominator *= (roots[index] - roots[j]);
        }
    }

    if (std::abs(denominator) < 1e-15) {
        return {1e-15, 1e-15};
    }
    return denominator;
}

}  // namespace

std::vector<std::complex<double>> StabilityAnalyzer::findRoots(
    const std::vector<double>& coefficients) {
    std::vector<double> normalized = coefficients;
    dropLeadingZeros(normalized);

    if (normalized.empty()) {
        return {};
    }

    const std::size_t degree = normalized.size() - 1;
    if (degree == 0) {
        return {};
    }
    if (degree == 1) {
        return {-normalized[1] / normalized[0]};
    }

    const double leading = normalized[0];
    for (double& coefficient : normalized) {
        coefficient /= leading;
    }

    // Начальные приближения раскладываем по спирали, чтобы они не совпадали.
    const std::complex<double> seed(0.4, 0.9);
    std::vector<std::complex<double>> roots(degree);
    std::complex<double> accumulator(1.0, 0.0);
    for (std::complex<double>& root : roots) {
        root = accumulator;
        accumulator *= seed;
    }

    for (int iteration = 0; iteration < 2000; ++iteration) {
        double maxDelta = 0.0;

        for (std::size_t i = 0; i < roots.size(); ++i) {
            const std::complex<double> delta =
                evaluate(normalized, roots[i]) / denominatorAt(roots, i);
            roots[i] -= delta;
            maxDelta = std::max(maxDelta, std::abs(delta));
        }

        if (maxDelta < 1e-12) {
            break;
        }
    }

    return roots;
}

StabilityReport StabilityAnalyzer::analyze(const std::vector<double>& coefficients) {
    StabilityReport report;

    std::vector<double> normalized = coefficients;
    dropLeadingZeros(normalized);
    if (normalized.size() < 2) {
        report.analyzed = false;
        report.message = "Линейный анализ устойчивости неприменим: нет характеристического уравнения.";
        return report;
    }

    report.analyzed = true;
    report.roots = findRoots(normalized);

    for (const std::complex<double>& root : report.roots) {
        report.maxMagnitude = std::max(report.maxMagnitude, std::abs(root));
    }

    const bool hasRootOnBoundary = std::any_of(
        report.roots.begin(), report.roots.end(),
        [](const std::complex<double>& root) {
            return std::abs(std::abs(root) - 1.0) <= kTolerance;
        });

    report.stable = report.maxMagnitude < 1.0 - kTolerance;
    report.marginal = !report.stable && hasRootOnBoundary;

    std::ostringstream message;
    if (report.stable) {
        message << "Система устойчива: все корни внутри единичного круга, max|z| = "
                << report.maxMagnitude << ".";
    } else if (report.marginal) {
        message << "Система на границе устойчивости: есть корень с |z| = 1, max|z| = "
                << report.maxMagnitude << ".";
    } else {
        message << "Система НЕУСТОЙЧИВА: есть корень вне единичного круга, max|z| = "
                << report.maxMagnitude << ".";
    }
    report.message = message.str();

    return report;
}

StabilityReport StabilityAnalyzer::analyze(const IModel& model) {
    StabilityReport report = analyze(model.characteristicPolynomial());
    report.equation = model.characteristicEquation();
    return report;
}

std::string StabilityAnalyzer::buildWarning(const IModel& model, const StabilityReport& report) {
    if (!report.analyzed) {
        return "Для модели \"" + model.title() +
               "\" линейный анализ устойчивости не выполняется.";
    }

    std::ostringstream out;
    out << "Модель: " << model.title() << "\n";
    out << "Характеристическое уравнение: " << report.equation << "\n";
    out << "Корни: ";
    for (std::size_t i = 0; i < report.roots.size(); ++i) {
        if (i > 0) {
            out << ", ";
        }
        out << report.roots[i];
    }
    out << "\n" << report.message << "\n";

    if (!report.stable) {
        out << "ВНИМАНИЕ: при выбранных коэффициентах переходный процесс расходится, "
               "результатам моделирования доверять нельзя.\n";
    }

    return out.str();
}
