#pragma once
#include <cmath>
#include <complex>
#include <ostream>
/** @brief Анализ устойчивости разомкнутой модели 1.4 по корню z=a. */
namespace StabilityAnalyzer {
/** @brief Корень характеристического уравнения линейной модели. */
inline std::complex<double> root(double a) { return {a, 0.0}; }
/** @brief Проверяет условие |a| < 1. */
inline bool isStable(double a) { return std::isfinite(a) && std::abs(root(a)) < 1.0; }
/** @brief Сообщает о нарушении условия асимптотической устойчивости. */
inline bool checkAndWarn(double a, std::ostream& out) {
    if (isStable(a)) return true;
    out << "Предупреждение: модель не является асимптотически устойчивой; |z| = " << std::abs(root(a)) << "\n";
    return false;
}
}
