/**
 * @file ODEModel33.h
 * @brief Дискретизированная модель ОДУ первого порядка (Модель 3.3).
 */

#pragma once

#include "Model.h"

/**
 * @class ODEModel33
 * @brief Тепловой / инерционный объект первого порядка dy/dt = -a*y + b*u,
 *        аппроксимированный явным методом Эйлера с шагом deltaT.
 */
class ODEModel33 : public Model {
public:
    /**
     * @brief Создаёт экземпляр модели ОДУ 3.3.
     * @param a Коэффициент затухания (обратная постоянная времени).
     * @param b Коэффициент усиления по управлению.
     * @param deltaT Шаг квантования времени (> 0).
     * @param y0 Начальная температура объекта.
     * @throws std::invalid_argument Если deltaT <= 0.
     */
    ODEModel33(double a, double b, double deltaT, double y0 = 0.0);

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

    /**
     * @brief Возвращает шаг дискретизации модели.
     * @return Значение шага времени deltaT.
     */
    double timeStep() const {
        return deltaT_;
    }

private:
    double a_;
    double b_;
    double deltaT_;
    double y0_;
    double yTau_;
};
