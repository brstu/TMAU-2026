#pragma once

#include <cstddef>

#include "ControlTypes.h"

namespace tmau::control {

/**
 * @file PidRegulator.h
 * @brief Дискретный ПИД-регулятор в инкрементной форме.
 */

/**
 * @brief Конфигурация регулятора.
 */
struct PidConfig {
    PidGains gains{};                        ///< Коэффициенты Kp, Ki, Kd.
    double sampleTime = 1.0;                 ///< Шаг квантования T0, с.
    ActuatorLimits limits{0.0, 10.0};        ///< Ограничения u.
};

/**
 * @brief Дискретный ПИД-регулятор с анти-windup.
 *
 * Реализован инкрементный алгоритм:
 * \f[
 *   \Delta u_k = K_p(e_k-e_{k-1}) + K_i T_0 e_k
 *              + \frac{K_d}{T_0}(e_k-2e_{k-1}+e_{k-2}),
 * \f]
 * \f[
 *   u_k = \operatorname{clamp}(u_{k-1} + \Delta u_k, u_{\min}, u_{\max}).
 * \f]
 *
 * При выходе на ограничение приращение ограничивается вместе с выходом:
 * интегральная составляющая не может «разогнать» u за пределы диапазона,
 * а при смене знака ошибки регулятор сразу уменьшает сигнал.
 */
class PidRegulator {
public:
    /**
     * @brief Создать регулятор.
     * @param config Коэффициенты, шаг квантования и пределы u.
     * @throws std::invalid_argument Для неконечных коэффициентов, T0 <= 0
     *         или неверных пределов.
     */
    explicit PidRegulator(const PidConfig& config);

    /**
     * @brief Вычислить управляющее воздействие на текущем шаге.
     * @param error Ошибка регулирования e[k] = w[k] - y[k].
     * @return Ограниченное управляющее воздействие u[k].
     * @throws std::invalid_argument Если error не является конечным числом.
     */
    double update(double error);

    /**
     * @brief Сбросить внутреннее состояние регулятора.
     */
    void reset();

    /// @return Текущее управляющее воздействие.
    double output() const noexcept { return output_; }
    /// @return Признак насыщения на последнем шаге.
    bool saturated() const noexcept { return saturated_; }
    /// @return Количество шагов, на которых сработало ограничение.
    std::size_t saturationCount() const noexcept { return saturationCount_; }
    /// @return Конфигурация регулятора.
    const PidConfig& config() const noexcept { return config_; }

private:
    PidConfig config_;
    double output_ = 0.0;
    double previousError_ = 0.0;
    double previousPreviousError_ = 0.0;
    bool saturated_ = false;
    std::size_t saturationCount_ = 0;
};

}  // namespace tmau::control
