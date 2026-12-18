/**
 * @file StabilityAnalyzer.h
 * @brief Описание оценки устойчивости линейного разностного объекта.
 */

#ifndef STABILITY_ANALYZER_H
#define STABILITY_ANALYZER_H

#include <complex>
#include <string>

/**
 * @brief Классификация по расположению корней относительно единичной окружности.
 * @note Отдельный статус предусмотрен для недопустимых числовых коэффициентов.
 */
enum class StabilityStatus {
    Stable,
    Boundary,
    Unstable,
    InvalidParameters
};

/**
 * @brief Корни характеристического уравнения и результат их классификации.
 * @details Устойчивость определяется по свободному движению линейной модели
 * 1.8; результат не учитывает коэффициенты ПИД-регулятора.
 */
struct StabilityReport {
    std::complex<double> firstRoot{};
    std::complex<double> secondRoot{};
    StabilityStatus status{StabilityStatus::InvalidParameters};

    /** @return true, только если оба корня строго внутри единичной окружности. */
    bool isStable() const;
    /** @brief Формирует сообщение с корнями, модулями и статусом. */
    std::string message() const;
};

/** @brief Аналитическое исследование собственной динамики модели 1.8. */
class StabilityAnalyzer {
public:
    // Характеристическое уравнение Model 1.8: z^2 - a1*z - a2 = 0.
    /**
     * @brief Решает квадратное характеристическое уравнение z^2-a1*z-a2=0.
     * @param a1 Коэффициент текущего состояния.
     * @param a2 Коэффициент предыдущего состояния.
     * @return Отчёт о корнях и их положении относительно единичной окружности.
     * @note Для сравнения модулей с единицей используется числовой допуск.
     */
    static StabilityReport analyzeModel18(double a1, double a2);
};

#endif
