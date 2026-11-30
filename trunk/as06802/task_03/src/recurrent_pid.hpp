/**
 * @file recurrent_pid.hpp
 * @brief Объявление дискретного рекуррентного ПИД-регулятора с защитой от насыщения актуатора.
 */

#pragma once

#include <stdexcept>

namespace var17_pid {

/**
 * @class ControllerParamError
 * @brief Исключение при некорректных коэффициентах настройки или пределах насыщения регулятора.
 */
class ControllerParamError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @struct ControllerTuning
 * @brief Структура настроечных параметров ПИД-регулятора и границ насыщения.
 */
struct ControllerTuning {
    double kp{1.0};        ///< Коэффициент пропорционального звена K_p.
    double ki{0.0};        ///< Коэффициент интегрального звена K_i.
    double kd{0.0};        ///< Коэффициент дифференциального звена K_d.
    double lowerLimit{-100.0}; ///< Нижнее ограничение управляющего воздействия u_min.
    double upperLimit{100.0};  ///< Верхнее ограничение управляющего воздействия u_max.
};

/**
 * @class RecurrentPidController
 * @brief Дискретный рекуррентный ПИД-регулятор с ограничением выходного сигнала (clamping anti-windup).
 * @details Вычисляет приращение сигнала управления:
 *          du(tau) = Kp * (e(tau) - e(tau-1)) + Ki * e(tau) * dt + (Kd / dt) * (e(tau) - 2*e(tau-1) + e(tau-2)),
 *          u(tau)  = clamp(u(tau-1) + du(tau), lowerLimit, upperLimit).
 */
class RecurrentPidController {
public:
    /**
     * @brief Инициализирует регулятор заданными коэффициентами и границами.
     * @param tuning Структура параметров настройки.
     * @throws ControllerParamError Если коэффициенты не конечны или lowerLimit >= upperLimit.
     */
    explicit RecurrentPidController(const ControllerTuning& tuning);

    /**
     * @brief Рассчитывает управляющее воздействие на текущем такте.
     * @param targetValue Заданное значение (уставка) w(tau).
     * @param actualValue Измеренное состояние объекта y(tau).
     * @param deltaT Шаг квантования времени (> 0).
     * @return Ограниченный сигнал управления u(tau).
     */
    double update(double targetValue, double actualValue, double deltaT);

    /**
     * @brief Обнуляет накопленный выходной сигнал и предысторию ошибок рассогласования.
     */
    void clearHistory() noexcept;

    /**
     * @brief Возвращает текущие настроечные коэффициенты регулятора.
     * @return Константная ссылка на структуру ControllerTuning.
     */
    const ControllerTuning& tuning() const noexcept;

    /**
     * @brief Возвращает значение последнего сформированного управляющего сигнала.
     * @return Сигнал u(tau).
     */
    double currentSignal() const noexcept;

private:
    ControllerTuning tuning_;
    double lastOutput_{0.0};
    double prevError1_{0.0};
    double prevError2_{0.0};
    bool initialized_{false};
};

} // namespace var17_pid
