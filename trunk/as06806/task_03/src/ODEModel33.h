/**
 * @file ODEModel33.h
 * @brief Разностная аппроксимация ОДУ первого порядка по явному методу Эйлера (Модель 3.3).
 */

#pragma once

#include <string>

#include "Model.h"

/**
 * @class ODEModel33
 * @brief Тепловое инерционное звено dy/dt = -a*y + b*u с предвычисленными параметрами шага.
 */
class ODEModel33 final : public Model {
public:
    /**
     * @brief Создаёт дискретный интегратор Эйлера для ОДУ 1-го порядка.
     * @param a Параметр естественного охлаждения / затухания.
     * @param b Коэффициент передачи по каналу нагрева u(t).
     * @param deltaT Период квантования времени (> 0).
     * @param y0 Начальное состояние (температура при t = 0).
     * @throws std::invalid_argument Если deltaT не положителен или не конечен.
     */
    ODEModel33(double a, double b, double deltaT, double y0 = 0.0);

    void reset() override;
    double step(double controlSignal) override;

    std::string name() const override;
    std::string csvName() const override;
    std::string equation() const override;

    /**
     * @brief Возвращает заданный интервал дискретизации по времени.
     */
    double timeStep() const {
        return spec_.dt;
    }

private:
    struct Spec {
        double decay;
        double gain;
        double dt;
        double initialOutput;
    };

    Spec spec_;
    double stateOutput_;
};
