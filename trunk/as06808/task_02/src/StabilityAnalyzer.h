#pragma once

#include <complex>
#include <string>
#include <vector>

#include "IModel.h"

/// Результат анализа устойчивости.
struct StabilityReport {
    bool analyzed = false;    ///< Был ли применим линейный анализ.
    bool stable = true;       ///< Все корни внутри единичного круга.
    bool marginal = false;    ///< Есть корни на границе единичного круга.
    double maxMagnitude = 0.0;///< Максимальный модуль корня.
    std::vector<std::complex<double>> roots; ///< Корни характеристического полинома.
    std::string equation;     ///< Характеристическое уравнение.
    std::string message;      ///< Готовое текстовое заключение.
};

/**
 * @brief Анализ устойчивости дискретной системы по корням на Z-плоскости.
 *
 * Дискретная система устойчива, если все корни её характеристического
 * уравнения лежат строго внутри единичного круга: |z_i| < 1.
 */
class StabilityAnalyzer {
public:
    /// Допуск при сравнении модулей корней с единицей.
    static constexpr double kTolerance = 1e-6;

    /**
     * @brief Найти комплексные корни полинома c0*z^n + c1*z^(n-1) + ... + cn.
     * @param coefficients Коэффициенты по убыванию степени.
     * @note Используется метод Дюрана - Кернера, применимый к любым полиномам.
     */
    static std::vector<std::complex<double>> findRoots(const std::vector<double>& coefficients);

    /// Проанализировать устойчивость по коэффициентам полинома.
    static StabilityReport analyze(const std::vector<double>& coefficients);

    /// Проанализировать устойчивость конкретной модели.
    static StabilityReport analyze(const IModel& model);

    /// Сформировать предупреждение для вывода в консоль перед симуляцией.
    static std::string buildWarning(const IModel& model, const StabilityReport& report);
};
