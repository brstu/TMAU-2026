#pragma once

#include <string>
#include <vector>

/**
 * @brief Общий интерфейс дискретной модели объекта управления.
 *
 * Модель получает текущее и предыдущее значения выхода и входа,
 * а возвращает значение выхода на следующем шаге дискретного времени.
 */
class IModel {
public:
    virtual ~IModel() = default;

    /**
     * @brief Выполнить один шаг моделирования.
     * @param yCurr Значение выхода y(tau).
     * @param yPrev Значение выхода y(tau - 1).
     * @param u Значение входа u(tau).
     * @param uPrev Значение входа u(tau - 1).
     * @return Значение выхода y(tau + 1).
     */
    virtual double nextY(double yCurr, double yPrev, double u, double uPrev) const = 0;

    /// Человекочитаемое название модели.
    virtual std::string title() const = 0;

    /**
     * @brief Коэффициенты характеристического полинома (по убыванию степени).
     *
     * Пустой вектор означает, что линейный анализ устойчивости неприменим
     * (нелинейная модель или дифференциальное уравнение).
     */
    virtual std::vector<double> characteristicPolynomial() const { return {}; }

    /// Текстовое представление характеристического уравнения.
    virtual std::string characteristicEquation() const { return {}; }
};
