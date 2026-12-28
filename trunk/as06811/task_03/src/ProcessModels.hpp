/**
 * @file ProcessModels.hpp
 * @brief Математические модели объектов управления варианта 10 (1.10, 2.2 и 3.4) для САУ с ПИД-регулятором.
 */

#pragma once

#include <array>
#include <string>

#include "IPlant.hpp"

namespace tmau::as06811 {

/**
 * @class DiscretePlant110
 * @brief Линейная дискретная модель 1.10 с запаздыванием входа на два такта.
 *
 * Уравнение: \f$y(\tau+1) = a_1 y(\tau) + b_1 u(\tau) + b_2 u(\tau-2)\f$.
 */
class DiscretePlant110 final : public IPlant {
public:
    /**
     * @brief Инициализирует коэффициенты линейной модели 1.10.
     * @param a1 Вес предыдущего выхода y(tau).
     * @param b1 Коэффициент прямого входа u(tau).
     * @param b2 Коэффициент задержанного входа u(tau - 2).
     */
    explicit DiscretePlant110(double a1 = 0.6, double b1 = 1.0, double b2 = 0.5);

    double advance(double controlSignal) override;
    void restart() override;
    std::string title() const override;
    std::string slug() const override;
    std::string describeFormula() const override;

private:
    double a1_;
    double b1_;
    double b2_;
    double yCurr_ = 0.0;
    std::array<double, 2> uDelay_{0.0, 0.0};
};

/**
 * @class ClampPlant22
 * @brief Нелинейная дискретная модель 2.2 с насыщением входного канала.
 *
 * Уравнение: \f$y(\tau+1) = a\,y(\tau) + b\,\operatorname{sat}(u(\tau), [u_{\min}, u_{\max}])\f$.
 */
class ClampPlant22 final : public IPlant {
public:
    /**
     * @brief Конструирует модель с внутренним ограничителем входа.
     * @param a Коэффициент инерционности по выходу.
     * @param b Коэффициент усиления по входу.
     * @param lowerBound Нижний порог насыщения входа.
     * @param upperBound Верхний порог насыщения входа.
     */
    explicit ClampPlant22(double a = 0.5, double b = 2.0, double lowerBound = -30.0, double upperBound = 30.0);

    double advance(double controlSignal) override;
    void restart() override;
    std::string title() const override;
    std::string slug() const override;
    std::string describeFormula() const override;

private:
    double a_;
    double b_;
    double lowerBound_;
    double upperBound_;
    double yCurr_ = 0.0;
};

/**
 * @class QuadraticEulerPlant34
 * @brief Нелинейная дифференциальная модель 3.4 по методу Эйлера с каналом управления.
 *
 * Обобщает уравнение ПР №1 \f$\dot{y} = -a y^2\f$ добавлением управляющего канала \f$b\,u(t)\f$:
 * \f$y(\tau+1) = y(\tau) + \Delta t\left(-a\,y^2(\tau) + b\,u(\tau)\right)\f$.
 */
class QuadraticEulerPlant34 final : public IPlant {
public:
    /**
     * @brief Инициализирует нелинейную тепловую модель по Эйлеру.
     * @param a Коэффициент квадратичного охлаждения.
     * @param b Коэффициент нагрева по каналу управления u(t).
     * @param dt Шаг численного интегрирования по времени (> 0).
     */
    explicit QuadraticEulerPlant34(double a = 0.002, double b = 0.2, double dt = 0.1);

    double advance(double controlSignal) override;
    void restart() override;
    std::string title() const override;
    std::string slug() const override;
    std::string describeFormula() const override;

    /** @brief Возвращает шаг дискретизации модели dt. */
    double timeStep() const noexcept { return dt_; }

private:
    double a_;
    double b_;
    double dt_;
    double yCurr_ = 0.0;
};

} // namespace tmau::as06811
