/**
 * @file LinearModel19.h
 * @brief Авторегрессионная линейная модель третьего порядка (Модель 1.9).
 */

#pragma once

#include <array>
#include <string>

#include "Model.h"

/**
 * @class LinearModel19
 * @brief Линейное дискретное звено 3-го порядка на основе кольцевого сдвига памяти:
 *        y(t+1) = a1*y(t) + a2*y(t-1) + a3*y(t-2) + b1*u(t).
 */
class LinearModel19 final : public Model {
public:
    /**
     * @brief Инициализирует коэффициенты регрессии и начальную предысторию выходов.
     * @param a1 Вес текущего выхода y(t).
     * @param a2 Вес выхода с задержкой на 1 такт y(t-1).
     * @param a3 Вес выхода с задержкой на 2 такта y(t-2).
     * @param b1 Прямой коэффициент усиления входного сигнала u(t).
     * @param y0 Начальное значение y(0).
     * @param yMinus1 Предыстория y(-1).
     * @param yMinus2 Предыстория y(-2).
     */
    LinearModel19(
        double a1,
        double a2,
        double a3,
        double b1,
        double y0 = 0.0,
        double yMinus1 = 0.0,
        double yMinus2 = 0.0
    );

    void reset() override;
    double step(double controlSignal) override;

    std::string name() const override;
    std::string csvName() const override;
    std::string equation() const override;

private:
    std::array<double, 3> arCoeffs_;
    double inputGain_;
    std::array<double, 3> seedState_;
    std::array<double, 3> stateWindow_;
};
