#pragma once

#include <string>

#include "IPlant.h"

namespace tmau::control {

/**
 * @file OdePlant.h
 * @brief Непрерывная модель первого порядка, решаемая методом Эйлера.
 */

/**
 * @brief Модель дифференциального уравнения (Model 3.7).
 *
 * Непрерывное уравнение и его явная дискретизация:
 * \f[
 *   \frac{dy}{dt} = -e^{a} y + b u, \qquad
 *   y_{k+1} = y_k + \Delta t\left(-e^{a} y_k + b u_k\right).
 * \f]
 * Шаг интегрирования совпадает с шагом квантования системы управления.
 */
class OdePlant final : public IPlant {
public:
    /**
     * @brief Создать модель дифференциального уравнения.
     * @param a Параметр затухания (входит в exp(a)).
     * @param b Коэффициент передачи по управлению.
     * @param sampleTime Шаг интегрирования dt, с.
     * @throws std::invalid_argument Если параметры не конечны или dt <= 0.
     */
    OdePlant(double a, double b, double sampleTime = 0.1);

    double step(double control) override;
    void reset() override;
    double output() const override;
    PlantKind kind() const override;
    double sampleTime() const override;
    std::string description() const override;

    /// @return Коэффициент a.
    double a() const noexcept { return a_; }
    /// @return Коэффициент b.
    double b() const noexcept { return b_; }
    /// @return Непрерывный коэффициент затухания exp(a).
    double decay() const;

    /**
     * @brief Дискретный полюс метода Эйлера.
     * @return z = 1 - dt * exp(a).
     */
    double pole() const;

    /**
     * @brief Задать начальное состояние.
     * @param value y[0].
     */
    void setState(double value);

private:
    double a_;
    double b_;
    double sampleTime_;
    double output_ = 0.0;
};

}  // namespace tmau::control
