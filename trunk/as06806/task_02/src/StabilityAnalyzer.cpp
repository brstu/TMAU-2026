#include "StabilityAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string_view>

#include "LinearModel19.h"

namespace {

using Complex = std::complex<double>;

Complex evaluateMonicPolynomial(const std::vector<double>& reduced, const Complex& z) {
    Complex result(1.0, 0.0);
    for (const double coeff : reduced) {
        result = result * z + coeff;
    }
    return result;
}

Complex durandKernerDenominator(const std::vector<Complex>& active, std::size_t idx) {
    Complex denom(1.0, 0.0);
    for (std::size_t j = 0; j < active.size(); ++j) {
        if (idx != j) {
            denom *= (active[idx] - active[j]);
        }
    }
    if (std::abs(denom) < 1e-30) {
        return Complex(1e-30, 1e-30);
    }
    return denom;
}

std::vector<Complex> solveDurandKerner(const std::vector<double>& reduced) {
    const std::size_t deg = reduced.size();
    std::vector<Complex> active(deg);
    const Complex seed(0.4, 0.9);
    Complex power(1.0, 0.0);
    for (std::size_t i = 0; i < deg; ++i) {
        active[i] = power;
        power *= seed;
    }

    for (int iter = 0; iter < 2000; ++iter) {
        double maxShift = 0.0;
        for (std::size_t i = 0; i < deg; ++i) {
            const Complex denom = durandKernerDenominator(active, i);
            const Complex shift = evaluateMonicPolynomial(reduced, active[i]) / denom;
            active[i] -= shift;
            maxShift = std::max(maxShift, std::abs(shift));
        }
        if (maxShift < 1e-14) {
            break;
        }
    }
    return active;
}

double normalizeZero(double value) {
    return std::fabs(value) < 1e-12 ? 0.0 : value;
}

const char* resolveModelLabel(std::string_view modelName) {
    if (modelName == "Модель 1.9") {
        return "Модель 1.9";
    }
    if (modelName == "Модель 2.1") {
        return "Модель 2.1";
    }
    if (modelName == "Модель 3.3") {
        return "Модель 3.3";
    }
    if (modelName == "Модель 1.1") {
        return "Модель 1.1";
    }
    if (modelName == "Модель 2.2") {
        return "Модель 2.2";
    }
    if (modelName == "Модель 2.3") {
        return "Модель 2.3";
    }
    return "Линейная модель";
}

void appendCharacteristicPolynomial(std::ostringstream& out, const std::vector<Complex>& poles) {
    if (poles.empty()) {
        out << "не задано";
        return;
    }
    if (poles.size() == 1) {
        out << "z - (" << normalizeZero(poles[0].real()) << ") = 0";
        return;
    }
    if (poles.size() == 2) {
        const double c1 = normalizeZero(-(poles[0] + poles[1]).real());
        const double c0 = normalizeZero((poles[0] * poles[1]).real());
        out << "z^2 + (" << c1 << ")z + (" << c0 << ") = 0";
        return;
    }
    if (poles.size() == 3) {
        const double c2 = normalizeZero(-(poles[0] + poles[1] + poles[2]).real());
        const double c1 = normalizeZero((poles[0] * poles[1] + poles[0] * poles[2] + poles[1] * poles[2]).real());
        const double c0 = normalizeZero(-(poles[0] * poles[1] * poles[2]).real());
        out << "z^3 + (" << c2 << ")z^2 + (" << c1 << ")z + (" << c0 << ") = 0";
        return;
    }
    out << "полином степени " << poles.size();
}

}  // namespace

std::vector<std::complex<double>> StabilityAnalyzer::polynomialRoots(const std::vector<double>& c) {
    if (c.empty()) {
        return {};
    }

    std::vector<Complex> roots;
    std::vector<double> reduced = c;

    // Отделяем нулевые корни z = 0, чтобы Дюран-Кернер точно сходился на кратных корнях в нуле.
    while (!reduced.empty() && std::fabs(reduced.back()) == 0.0) {
        roots.emplace_back(0.0, 0.0);
        reduced.pop_back();
    }

    if (const std::size_t deg = reduced.size(); deg == 1) {
        roots.emplace_back(-reduced[0], 0.0);
    } else if (deg > 1) {
        const std::vector<Complex> active = solveDurandKerner(reduced);
        roots.insert(roots.end(), active.begin(), active.end());
    }

    std::sort(roots.begin(), roots.end(), [](const Complex& l, const Complex& r) {
        return std::abs(l) > std::abs(r);
    });

    return roots;
}

bool StabilityAnalyzer::juryStableCubic(double c2, double c1, double c0) {
    const double pPlus1 = 1.0 + c2 + c1 + c0;
    const double pMinus1 = -1.0 + c2 - c1 + c0;

    if (!(pPlus1 > kBoundaryEps)) {
        return false;
    }
    if (!(-pMinus1 > kBoundaryEps)) {
        return false;
    }
    if (!(std::fabs(c0) < 1.0 - kBoundaryEps)) {
        return false;
    }

    const double b0 = c0 * c0 - 1.0;
    const double b2 = c0 * c2 - c1;
    return std::fabs(b0) - std::fabs(b2) > kBoundaryEps;
}

StabilityReport StabilityAnalyzer::analyze(const Model& model) {
    StabilityReport report;
    report.equation = model.equation();

    if (!model.isLinear()) {
        report.status = StabilityStatus::NotApplicable;
        report.summary = "Нелинейная модель: анализ полюсов на Z-плоскости неприменим.";
        return report;
    }

    report.poles = model.poles();
    double maxModulus = 0.0;
    for (const auto& pole : report.poles) {
        maxModulus = std::max(maxModulus, std::abs(pole));
    }
    report.spectralRadius = maxModulus;

    if (const auto* m19 = dynamic_cast<const LinearModel19*>(&model)) {
        if (const bool juryOk = juryStableCubic(-m19->a1(), -m19->a2(), -m19->a3());
            juryOk && maxModulus < 1.0 - kBoundaryEps) {
            report.status = StabilityStatus::Stable;
            report.summary = "Система устойчива (критерий Джури выполнен, все корни внутри |z| < 1).";
        } else if (std::fabs(maxModulus - 1.0) <= 1e-5) {
            report.status = StabilityStatus::Marginal;
            report.summary = "Система на границе устойчивости (|z|max = 1).";
        } else {
            report.status = StabilityStatus::Unstable;
            report.summary = "Система неустойчива (имеется корень с |z| > 1).";
        }
        return report;
    }

    if (maxModulus < 1.0 - kBoundaryEps) {
        report.status = StabilityStatus::Stable;
        report.summary = "Система устойчива (все полюса лежат строго внутри единичного круга |z| < 1).";
    } else if (std::fabs(maxModulus - 1.0) <= kBoundaryEps) {
        report.status = StabilityStatus::Marginal;
        report.summary = "Система находится на границе устойчивости (|z|max = 1).";
    } else {
        report.status = StabilityStatus::Unstable;
        report.summary = "Система неустойчива (|z|max > 1).";
    }

    return report;
}

std::string StabilityAnalyzer::formatWarning(const StabilityReport& report, const std::string& modelName) {
    if (!report.requiresWarning()) {
        return "";
    }

    const char* safeName = resolveModelLabel(modelName);

    std::ostringstream out;
    out << std::fixed << std::setprecision(6);

    if (report.status == StabilityStatus::Marginal) {
        out << "ПРЕДУПРЕЖДЕНИЕ: " << safeName << " находится на границе устойчивости (|z| = 1).\n";
    } else {
        out << "ПРЕДУПРЕЖДЕНИЕ: " << safeName << " неустойчива — процесс будет расходиться!\n";
    }

    out << "  Характеристическое уравнение: ";
    appendCharacteristicPolynomial(out, report.poles);
    out << "\n  Спектральный радиус |z|max = " << report.spectralRadius
        << " (критерий устойчивости: |z| < 1).";

    return out.str();
}