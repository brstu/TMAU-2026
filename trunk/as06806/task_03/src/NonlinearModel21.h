/**
 * @file NonlinearModel21.h
 * @brief Нелинейная дискретная модель объекта управления (Модель 2.1).
 */

#pragma once

#include "Model.h"

/**
 * @class NonlinearModel21
 * @brief Нелинейный объект с квадратичной обратной связью и гармоникой входа:
 *        y(t+1) = a*y(t) - b*y(t-1)^2 + c*u(t) + d*sin(u(t-1)).
 */
class NonlinearModel21 : public Model {
public:
    /**
     * @brief Создаёт экземпляр нелинейной модели 2.1.
     * @param a Коэффициент линейного члена y(t).
     * @param b Коэффициент квадратичной нелинейности y(t-1)^2.
     * @param c Коэффициент прямого усиления по u(t).
     * @param d Амплитуда синусоидальной составляющей u(t-1).
     * @param y0 Начальное значение y(0).
     * @param yMinus1 Предыстория y(-1).
     * @param uMinus1 Предыстория u(-1).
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

    /** @copydoc Model::step */
    double step(double u) override;

    /** @copydoc Model::reset */
    void reset() override;

    /** @copydoc Model::name */
    std::string name() const override;

    /** @copydoc Model::csvName */
    std::string csvName() const override;

    /** @copydoc Model::equation */
    std::string equation() const override;

private:
    double a_;
    double b_;
    double c_;
    double d_;
    double y0_;
    double yMinus1Init_;
    double uMinus1Init_;
    double yTau_;
    double yTauMinus1_;
    double uTauMinus1_;
};
