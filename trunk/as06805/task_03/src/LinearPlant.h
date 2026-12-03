#pragma once

#include <string>
#include <utility>

#include "IPlant.h"

namespace tmau::control {

/**
 * @file LinearPlant.h
 * @brief Линейная дискретная модель второго порядка (Model 1.3).
 */

/**
 * @brief Линейное инерционное звено второго порядка.
 *
 * Разностное уравнение:
 * \f[
 *   y_{k+1} = a_1 y_k + a_2 y_{k-1} + b u_k.
 * \f]
 * Характеристическое уравнение \f$z^2 - a_1 z - a_2 = 0\f$ имеет корни,
 * которые можно получить методом poles().
 */
class LinearPlant final : public IPlant {
public:
    /**
     * @brief Создать линейную модель.
     * @param a1 Коэффициент при y[k].
     * @param a2 Коэффициент при y[k-1].
     * @param b Коэффициент передачи по управлению.
     * @param sampleTime Шаг квантования T0, с.
     * @throws std::invalid_argument Если параметры не конечны или T0 <= 0.
     */
    LinearPlant(double a1, double a2, double b, double sampleTime = 1.0);

    double step(double control) override;
    void reset() override;
    double output() const override;
    PlantKind kind() const override;
    double sampleTime() const override;
    std::string description() const override;

    /// @return Коэффициент a1.
    double a1() const noexcept { return a1_; }
    /// @return Коэффициент a2.
    double a2() const noexcept { return a2_; }
    /// @return Коэффициент b.
    double b() const noexcept { return b_; }

    /**
     * @brief Корни характеристического уравнения.
     * @return Пара вещественных корней z1, z2 (для данных параметров).
     */
    std::pair<double, double> poles() const;

    /**
     * @brief Задать начальное состояние.
     * @param current y[0].
     * @param previous y[-1].
     */
    void setState(double current, double previous);

private:
    double a1_;
    double a2_;
    double b_;
    double sampleTime_;
    double current_ = 0.0;
    double previous_ = 0.0;
};

}  // namespace tmau::control
