/**
 * @file LinearModel19.h
 * @brief Линейная дискретная модель объекта управления (Модель 1.9).
 */

#pragma once

#include "Model.h"

/**
 * @class LinearModel19
 * @brief Линейный объект третьего порядка:
 *        y(t+1) = a1*y(t) + a2*y(t-1) + a3*y(t-2) + b1*u(t).
 */
class LinearModel19 : public Model {
public:
    /**
     * @brief Создаёт экземпляр линейной модели 1.9.
     * @param a1 Коэффициент при y(t).
     * @param a2 Коэффициент при y(t-1).
     * @param a3 Коэффициент при y(t-2).
     * @param b1 Коэффициент усиления по входу u(t).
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
    double a1_;
    double a2_;
    double a3_;
    double b1_;
    double y0_;
    double yMinus1Init_;
    double yMinus2Init_;
    double yTau_;
    double yTauMinus1_;
    double yTauMinus2_;
};
