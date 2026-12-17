#pragma once

#include "ProcessModel.h"

namespace lab01 {

/**
 * @brief Модель 3.1 — свободное линейное затухание.
 *
 * Уравнение \f$\dot y = -a y\f$ решается явным методом Эйлера:
 * \f[
 *   y_{t+1} = y_t - \Delta t\,a\,y_t = (1-a\Delta t)y_t.
 * \f]
 * Вход u не входит в уравнение, поэтому объект структурно неуправляем:
 * процесс полностью определяется начальным условием y0.
 */
class EulerDecayModel final : public ProcessModel {
public:
    /**
     * @param a Коэффициент затухания.
     * @param dt Положительный шаг интегрирования.
     * @param initialY Начальное значение выхода.
     * @throws std::invalid_argument Если параметры недопустимы.
     */
    EulerDecayModel(double a, double dt, double initialY);

    double advance(double input) override;
    void reset() override;
    StabilityReport stability() const override;
    const char* displayName() const override;

private:
    double a_;        ///< Коэффициент затухания.
    double dt_;       ///< Шаг интегрирования.
    double initial_;  ///< Начальное значение y0.
};

} // namespace lab01
