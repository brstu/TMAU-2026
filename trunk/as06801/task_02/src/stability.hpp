#pragma once
// Модуль анализа устойчивости линейных дискретных моделей.
//
// Для модели y_{t+1} = yc[0]*y_t + yc[1]*y_{t-1} + ... + (члены с входом u) входной сигнал
// на устойчивость не влияет. Характеристическое уравнение на Z-плоскости (m = yc.size()):
//     z^m - yc[0]*z^(m-1) - ... - yc[m-1] = 0.
// Система устойчива, если все корни лежат строго внутри единичной окружности |z| < 1.
#include <algorithm>
#include <cmath>
#include <complex>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace detail {

using Complex = std::complex<double>;

// Значение многочлена p[0]*x^m + ... + p[m] по схеме Горнера.
inline Complex polyValue(const std::vector<Complex>& p, const Complex& x) {
    Complex val = p[0];
    for (size_t j = 1; j < p.size(); ++j) val = val * x + p[j];
    return val;
}

// Произведение (z[i] - z[j]) по всем j != i.
inline Complex rootsProduct(const std::vector<Complex>& z, size_t i) {
    Complex den = 1;
    for (size_t j = 0; j < z.size(); ++j) {
        if (j != i) den *= (z[i] - z[j]);
    }
    return den;
}

// Одна итерация метода Дюрана–Кернера; возвращает максимальную поправку.
inline double durandKernerStep(const std::vector<Complex>& p, std::vector<Complex>& z) {
    double delta = 0;
    for (size_t i = 0; i < z.size(); ++i) {
        Complex den = rootsProduct(z, i);
        if (std::abs(den) < 1e-14) den = 1e-14;
        const Complex d = polyValue(p, z[i]) / den;
        z[i] -= d;
        delta = std::max(delta, std::abs(d));
    }
    return delta;
}

// Текст "zN = re+imi (|z|=модуль)" для вывода корня.
inline std::string formatRoot(size_t index, const Complex& z, bool last) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4) << "z" << index << " = " << z.real()
       << std::showpos << z.imag() << std::noshowpos << "i (|z|=" << std::abs(z) << ")";
    if (!last) os << "; ";
    return os.str();
}

// Все корни многочлена p (p[0] = 1).
inline std::vector<Complex> findRoots(const std::vector<Complex>& p) {
    std::vector<Complex> z(p.size() - 1);
    const Complex seed(0.4, 0.9);
    for (size_t i = 0; i < z.size(); ++i) z[i] = std::pow(seed, static_cast<int>(i));
    for (int it = 0; it < 2000; ++it) {
        if (durandKernerStep(p, z) < 1e-13) break;
    }
    return z;
}

}  // namespace detail

// Результат анализа устойчивости.
struct StabilityReport {
    bool stable = true;
    double spectralRadius = 0;  // максимальный модуль корня
    std::vector<detail::Complex> roots;

    // Текстовое описание корней для вывода в консоль.
    std::string description() const {
        if (roots.empty()) return "характеристическое уравнение не содержит корней (нет обратной связи по y)";
        std::string text = "корни характеристического уравнения: ";
        for (size_t i = 0; i < roots.size(); ++i) {
            text += detail::formatRoot(i + 1, roots[i], i + 1 == roots.size());
        }
        return text;
    }
};

class StabilityAnalyzer {
public:
    // Корень на самой границе |z| = 1 считается неустойчивым (процесс не затухает).
    static constexpr double kMargin = 1e-9;

    // yc[j] — коэффициент при y_{t-j} в правой части модели.
    static StabilityReport analyze(const std::vector<double>& yc) {
        std::vector<detail::Complex> p(yc.size() + 1);  // p[0] = 1 (старший), p[j] = -yc[j-1]
        p[0] = 1;
        for (size_t j = 1; j < p.size(); ++j) p[j] = -yc[j - 1];

        StabilityReport report;
        report.roots = detail::findRoots(p);
        for (const auto& z : report.roots) {
            report.spectralRadius = std::max(report.spectralRadius, std::abs(z));
        }
        report.stable = report.spectralRadius < 1.0 - kMargin;
        return report;
    }

    static bool isStable(const std::vector<double>& yc) { return analyze(yc).stable; }
};
