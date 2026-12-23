#pragma once
/**
 * @file PidController.h
 * @brief Дискретный ПИД-регулятор с инкрементной формой и Anti-windup.
 */

namespace tmau::as06801 {

/**
 * @brief Параметры настройки ПИД-регулятора.
 */
struct PidParams {
    double kp = 1.0;     ///< Пропорциональный коэффициент K_p.
    double ki = 0.0;     ///< Интегральный коэффициент K_i.
    double kd = 0.0;     ///< Дифференциальный коэффициент K_d.
    double minOutput = 0.0;   ///< Нижняя граница управляющего сигнала.
    double maxOutput = 100.0; ///< Верхняя граница управляющего сигнала.
};

/**
 * @brief Дискретный ПИД-регулятор (инкрементный алгоритм).
 *
 * На каждом такте квантования dt вычисляется приращение
 * \f$\Delta u_\tau = K_p(e_\tau-e_{\tau-1}) + K_i e_\tau \Delta t
 * + \frac{K_d}{\Delta t}(e_\tau-2e_{\tau-1}+e_{\tau-2})\f$,
 * после чего управление ограничивается диапазоном [minOutput, maxOutput].
 *
 * Реализован Anti-windup методом условного интегрирования: если
 * неограниченное управление выходит за предел в сторону текущей ошибки,
 * интегральная составляющая на этом такте не накапливается.
 */
class PidController {
public:
    /**
     * @brief Создаёт регулятор.
     * @param params Коэффициенты и пределы управляющего сигнала.
     * @param dt Шаг квантования, dt > 0.
     * @throws std::invalid_argument При некорректных параметрах.
     */
    PidController(const PidParams& params, double dt);

    /**
     * @brief Выполняет один такт регулирования.
     * @param error Ошибка регулирования e = w - y.
     * @return Управляющее воздействие u_tau в пределах [minOutput, maxOutput].
     * @throws std::invalid_argument Если ошибка не является конечным числом.
     */
    double update(double error);

    /// @brief Сбрасывает накопленное состояние (e_{tau-1}, e_{tau-2}, u).
    void reset();

    /// @brief Текущее управляющее воздействие (последнее рассчитанное).
    double output() const { return output_; }

    /// @brief Параметры регулятора.
    const PidParams& params() const { return params_; }

    /// @brief Шаг квантования.
    double dt() const { return dt_; }

private:
    PidParams params_;
    double dt_;
    double previousError_ = 0.0;         ///< e_{tau-1}
    double previousPreviousError_ = 0.0; ///< e_{tau-2}
    double output_ = 0.0;                ///< u_{tau-1}
};

}  // namespace tmau::as06801
