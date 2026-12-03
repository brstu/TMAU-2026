#pragma once

#include <string>

#include "IPlant.h"

namespace tmau::control {

/**
 * @file FrictionPlant.h
 * @brief Нелинейная модель с экспоненциальным трением (Model 2.5).
 */

/**
 * @brief Нелинейный объект с знаковой экспоненциальной характеристикой.
 *
 * Разностное уравнение:
 * \f[
 *   y_{k+1} = a y_k + b\,\operatorname{sign}(u_k)
 *             \left(1 - e^{-|u_k|}\right).
 * \f]
 * Нелинейность ограничивает выход при больших |u|, поэтому для точного
 * выхода на задание необходим интегральный канал регулятора.
 */
class FrictionPlant final : public IPlant {
public:
    /**
     * @brief Создать нелинейную модель.
     * @param a Коэффициент инерции.
     * @param b Коэффициент передачи нелинейности.
     * @param sampleTime Шаг квантования T0, с.
     * @throws std::invalid_argument Если параметры не конечны или T0 <= 0.
     */
    FrictionPlant(double a, double b, double sampleTime = 1.0);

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

    /**
     * @brief Статическая нелинейность трения.
     * @param control Вход нелинейности.
     * @return sign(control) * (1 - exp(-|control|)).
     */
    static double friction(double control);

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
