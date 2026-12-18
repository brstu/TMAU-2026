#include "StabilityAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace {

using Complex = std::complex<double>;

constexpr int kMaxIterations = 5000;
constexpr double kConvergence = 1e-14;
constexpr double kMinDenominator = 1e-14;

// Коэффициенты многочлена от старшего к младшему: 1, -c[0], ..., -c[m-1].
std::vector<Complex> characteristicPolynomial(const std::vector<double>& feedback) {
    std::vector<Complex> coefficients;
    coefficients.reserve(feedback.size() + 1);
    coefficients.emplace_back(1.0);
    for (const double c : feedback) coefficients.emplace_back(-c);
    return coefficients;
}

// Значение многочлена в точке x (схема Горнера).
Complex evaluate(const std::vector<Complex>& coefficients, const Complex& x) {
    Complex value = 0.0;
    for (const Complex& c : coefficients) value = value * x + c;
    return value;
}

// Поправка метода Дюрана–Кернера для приближения номер i.
Complex correction(const std::vector<Complex>& coefficients, const std::vector<Complex>& guess,
                   std::size_t i) {
    Complex denominator = 1.0;
    for (std::size_t j = 0; j < guess.size(); ++j) {
        if (j != i) denominator *= guess[i] - guess[j];
    }
    if (std::abs(denominator) < kMinDenominator) denominator = kMinDenominator;
    return evaluate(coefficients, guess[i]) / denominator;
}

std::vector<Complex> findRoots(const std::vector<Complex>& coefficients) {
    const std::size_t degree = coefficients.size() - 1;
    std::vector<Complex> roots(degree);

    // Начальные приближения — степени числа, не лежащего на окружности и не вещественного.
    const Complex seed(0.4, 0.9);
    Complex power = 1.0;
    for (Complex& root : roots) {
        root = power;
        power *= seed;
    }

    for (int iteration = 0; iteration < kMaxIterations; ++iteration) {
        double largest = 0.0;
        for (std::size_t i = 0; i < degree; ++i) {
            const Complex delta = correction(coefficients, roots, i);
            roots[i] -= delta;
            largest = std::max(largest, std::abs(delta));
        }
        if (largest < kConvergence) break;
    }
    return roots;
}

void appendRoot(std::ostringstream& out, std::size_t number, const Complex& root) {
    out << "z" << number << " = " << root.real() << (root.imag() < 0 ? " - " : " + ")
        << std::fabs(root.imag()) << "i, |z" << number << "| = " << std::abs(root);
}

}  // namespace

std::string StabilityReport::message() const {
    std::ostringstream out;
    out << std::fixed << std::setprecision(4);
    if (roots.empty()) {
        out << "Характеристическое уравнение не содержит корней (обратной связи по y нет). ";
    } else {
        out << "Корни характеристического уравнения: ";
        for (std::size_t i = 0; i < roots.size(); ++i) {
            if (i > 0) out << "; ";
            appendRoot(out, i + 1, roots[i]);
        }
        out << ". ";
    }

    switch (status) {
        case StabilityStatus::Stable:
            out << "Система асимптотически устойчива: все корни внутри единичной окружности.";
            break;
        case StabilityStatus::Boundary:
            out << "Система на границе устойчивости (|z| = 1): процесс не затухает.";
            break;
        case StabilityStatus::Unstable:
            out << "Система неустойчива (|z| > 1): процесс расходится.";
            break;
    }
    return out.str();
}

StabilityReport StabilityAnalyzer::analyze(const std::vector<double>& feedback) {
    if (const bool allFinite = std::all_of(feedback.begin(), feedback.end(),
                                           [](double c) { return std::isfinite(c); });
        !allFinite) {
        throw std::invalid_argument("Коэффициенты модели должны быть конечными числами");
    }

    StabilityReport report;
    report.roots = findRoots(characteristicPolynomial(feedback));
    for (const Complex& root : report.roots) {
        // std::max игнорирует NaN, поэтому корень, не ставший числом (переполнение), учитываем отдельно.
        const double magnitude = std::abs(root);
        report.spectralRadius = std::isfinite(magnitude)
            ? std::max(report.spectralRadius, magnitude)
            : std::numeric_limits<double>::infinity();
    }

    if (const double radius = report.spectralRadius; radius > 1.0 + kTolerance) {
        report.status = StabilityStatus::Unstable;
    } else if (radius >= 1.0 - kTolerance) {
        report.status = StabilityStatus::Boundary;
    } else {
        report.status = StabilityStatus::Stable;
    }
    return report;
}