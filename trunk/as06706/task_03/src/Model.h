#pragma once

#include <string>
#include <vector>

/**
 * @brief Базовый класс математической модели объекта управления.
 *
 * Модель не хранит состояние: очередное значение вычисляется по известным
 * векторам выходов @c y и управляющих воздействий @c u.
 */
class Model {
public:
    virtual ~Model() = default;

    /// Человекочитаемое название модели.
    virtual std::string name() const = 0;

    /// Формула модели для вывода в консоль и отчёт.
    virtual std::string formula() const = 0;

    /**
     * @brief Вычисляет y(tau + 1).
     * @param tau номер текущего шага (начиная с нуля)
     * @param y известные значения выхода, y[tau] — текущее состояние
     * @param u известные управляющие воздействия, u[tau] — текущее воздействие
     * @param dt шаг интегрирования для дифференциальных моделей
     * @return значение выхода на следующем шаге
     */
    virtual double nextStep(int tau,
                            const std::vector<double>& y,
                            const std::vector<double>& u,
                            double dt) const = 0;
};
