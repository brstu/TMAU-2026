#include "StabilityAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

#include "LinearModel19.h"

std::vector<std::complex<double>> StabilityAnalyzer::polynomialRoots(const std::vector<double>& c) {
    using Complex = std::complex<double>;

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

    const std::size_t deg = reduced.size();
    if (deg == 1) {
        roots.emplace_back(-reduced[0], 0.0);
    } else if (deg > 1) {
        auto evaluate = [&](const Complex& z) {
            Complex result(1.0, 0.0);
            for (double coeff : reduced) {
                result = result * z + coeff;
            }
            return result;
        };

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
                Complex denom(1.0, 0.0);
                for (std::size_t j = 0; j < deg; ++j) {
                    if (i != j) {
                        denom *= (active[i] - active[j]);
                    }
                }
                if (std::abs(denom) < 1e-30) {
                    denom = Complex(1e-30, 1e-30);
                }
                const Complex shift = evaluate(active[i]) / denom;
                active[i] -= shift;
                maxShift = std::max(maxShift, std::abs(shift));
            }
            if (maxShift < 1e-14) {
                break;
            }
        }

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
        const bool juryOk = juryStableCubic(-m19->a1(), -m19->a2(), -m19->a3());
        if (juryOk && maxModulus < 1.0 - kBoundaryEps) {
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

    std::ostringstream out;
    out << std::fixed << std::setprecision(6);

    if (report.status == StabilityStatus::Marginal) {
        out << "ПРЕДУПРЕЖДЕНИЕ: " << modelName << " находится на границе устойчивости (|z| = 1).\n";
    } else {
        out << "ПРЕДУПРЕЖДЕНИЕ: " << modelName << " неустойчива — процесс будет расходиться!\n";
    }

    out << "  Характеристическое уравнение: " << report.equation << "\n"
        << "  Спектральный радиус |z|max = " << report.spectralRadius
        << " (критерий устойчивости: |z| < 1).";

    return out.str();
}
