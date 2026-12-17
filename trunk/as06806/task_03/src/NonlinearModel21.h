/**
 * @file NonlinearModel21.h
 * @brief Нелинейный объект управления с квадратичным торможением и синусоидальным запаздыванием.
 */

#pragma once

#include <string>

#include "Model.h"

/**
 * @class NonlinearModel21
 * @brief Реализация Модели 2.1 со структурированным хранением коэффициентов и фазовой памяти:
 *        y(t+1) = a*y(t) - b*y(t-1)^2 + c*u(t) + d*sin(u(t-1)).
 */
class NonlinearModel21 final : public Model {
public:
    /**
     * @brief Конструирует объект 2.1 с набором коэффициентов и начальных условий.
     * @param a Коэффициент линейной инерции при y(t).
     * @param b Вес квадратичной обратной связи по y(t-1)^2.
     * @param c Коэффициент прямого прохождения входного сигнала u(t).
     * @param d Амплитуда тригонометрического слагаемого от u(t-1).
     * @param y0 Начальный выход y(0).
     * @param yMinus1 Предыдущий выход y(-1).
     * @param uMinus1 Предыдущее управление u(-1).
     */
    NonlinearModel21(
        double a,
        double b,
        double c,
        double d,
        double y0 = 0.0,
        double yMinus1 = 0.0,
        double uMinus1 = 0.0
    );

    void reset() override;
    double step(double controlSignal) override;

    std::string name() const override;
    std::string csvName() const override;
    std::string equation() const override;

private:
    struct Coefficients {
        double linearY;
        double quadraticY;
        double directU;
        double sineLagU;
    };

    struct PhaseMemory {
        double currentY;
        double delayedY;
        double delayedU;
    };

    Coefficients coeffs_;
    PhaseMemory origin_;
    PhaseMemory runtime_;
};
