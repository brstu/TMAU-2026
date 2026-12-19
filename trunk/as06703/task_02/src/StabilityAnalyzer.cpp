#include "StabilityAnalyzer.h"

#include <cmath>
#include <complex>
#include <sstream>
#include <stdexcept>

namespace {

    std::string formatRoots(const std::vector<double>& roots) {
        std::ostringstream oss;
        oss << "[";
        for (std::size_t i = 0; i < roots.size(); ++i) {
            if (i) oss << ", ";
            oss << roots[i];
        }
        oss << "]";
        return oss.str();
    }

} // namespace

StabilityResult StabilityAnalyzer::analyzeLinear(const std::vector<double>& coefficients) {
    if (coefficients.empty()) {
        throw std::invalid_argument("Список коэффициентов не может быть пустым");
    }

    StabilityResult result;
    result.isStable = true;

    if (coefficients.size() == 1) {
        // z + a_0 = 0  =>  z = -a_0
        double root = -coefficients[0];
        result.roots = { std::abs(root) };
        if (std::abs(root) >= 1.0 - 1e-12) {
            result.isStable = false;
        }
    }
    else if (coefficients.size() == 2) {
        // z^2 + a_1*z + a_0 = 0
        double a1 = coefficients[1];
        double a0 = coefficients[0];
        double disc = a1 * a1 - 4.0 * a0;

        std::complex<double> r1, r2;
        if (disc >= 0.0) {
            r1 = std::complex<double>((-a1 + std::sqrt(disc)) / 2.0, 0.0);
            r2 = std::complex<double>((-a1 - std::sqrt(disc)) / 2.0, 0.0);
        }
        else {
            r1 = std::complex<double>(-a1 / 2.0, std::sqrt(-disc) / 2.0);
            r2 = std::complex<double>(-a1 / 2.0, -std::sqrt(-disc) / 2.0);
        }

        double m1 = std::abs(r1);
        double m2 = std::abs(r2);
        result.roots = { m1, m2 };

        if (m1 >= 1.0 - 1e-12 || m2 >= 1.0 - 1e-12) {
            result.isStable = false;
        }
    }
    else {
        throw std::invalid_argument("Поддерживаются только полиномы степени 1 и 2");
    }

    std::ostringstream oss;
    if (result.isStable) {
        oss << "Система устойчива. |z| = " << formatRoots(result.roots)
            << " — все корни внутри единичной окружности.";
    }
    else {
        oss << "ВНИМАНИЕ: Система НЕУСТОЙЧИВА! |z| = " << formatRoots(result.roots)
            << " — имеются корни на границе или вне единичной окружности (|z| >= 1).";
    }
    result.message = oss.str();
    return result;
}

StabilityResult StabilityAnalyzer::analyzeFirstOrder(double a) {
    // z - a = 0  <=>  z + (-a) = 0
    return analyzeLinear({ -a });
}

StabilityResult StabilityAnalyzer::analyzeSecondOrderNonlinear(double a1, double a2, double b) {
    (void)a1;
    (void)b;
    // z^2 + a2 = 0  =>  коэффициенты {a_0 = a2, a_1 = 0}
    return analyzeLinear({ a2, 0.0 });
}

StabilityResult StabilityAnalyzer::analyzeEulerLinearized(double a1, double a2, double b, double dt) {
    (void)a2;
    (void)b;
    // z - (1 - a1*dt) = 0
    return analyzeFirstOrder(1.0 - a1 * dt);
}