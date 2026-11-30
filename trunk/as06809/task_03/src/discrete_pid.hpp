/**
 * @file discrete_pid.hpp
 * @brief Объявление дискретного инкрементного ПИД-регулятора с ограничением выхода (Anti-windup).
 */

#pragma once

#include <stdexcept>

namespace var16_sau {

/**
 * @class PidParameterException
 * @brief Исключение при некорректных коэффициентах настройки или пределах насыщения регулятора.
 */
class PidParameterException final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @struct RegulatorCoeffs
 * @brief Набор коэффициентов ПИД-закона и ограничений исполнительного механизма.
 */
struct RegulatorCoeffs {
    double kp{1.0};       ///< Коэффициент пропорциональной составляющей K_p.
    double ki{0.0};       ///< Коэффициент интегральной составляющей K_i.
    double kd{0.0};       ///< Коэффициент дифференциальной составляющей K_d.
    double minOut{-100.0}; ///< Нижняя граница насыщения управляющего сигнала u_min.
    double maxOut{100.0};  ///< Верхняя граница насыщения управляющего сигнала u_max.
};

/**
 * @class DiscretePidController
 * @brief Дискретный рекуррентный ПИД-регулятор с ограничением выходного сигнала (clamping anti-windup).
 * @details Реализует разностный закон управления:
 *          du(tau) = Kp * (e(tau) - e(tau-1)) + Ki * e(tau) * dt + (Kd / dt) * (e(tau) - 2*e(tau-1) + e(tau-2)),
 *          u(tau)  = clamp(u(tau-1) + du(tau), minOut, maxOut).
 */
class DiscretePidController {
public:
    /**
     * @brief Инициализирует регулятор с заданными коэффициентами.
     * @param coeffs Структура коэффициентов и границ насыщения.
     * @throws PidParameterException Если коэффициенты не конечны или minOut >= maxOut.
     */
    explicit DiscretePidController(const RegulatorCoeffs& coeffs);

    /**
     * @brief Вычисляет управляющий сигнал на текущем дискретном шаге.
     * @param setpoint Требуемое значение уставки w(tau).
     * @param measurement Измеренный выход объекта y(tau).
     * @param timeStep Шаг дискретизации delta_t (> 0).
     * @return Ограниченное управляющее воздействие u(tau).
     */
    double evaluate(double setpoint, double measurement, double timeStep);

    /**
     * @brief Сбрасывает накопленное управление u(tau-1) и историю ошибок рассогласования.
     */
    void resetMemory() noexcept;

    /**
     * @brief Возвращает текущую структуру коэффициентов регулятора.
     * @return Константная ссылка на RegulatorCoeffs.
     */
    const RegulatorCoeffs& coeffs() const noexcept;

    /**
     * @brief Возвращает последнее сформированное управляющее воздействие.
     * @return Текущий выход регулятора u(tau).
     */
    double lastSignal() const noexcept;

private:
    RegulatorCoeffs coeffs_;
    double storedU_{0.0};
    double prevErr1_{0.0};
    double prevErr2_{0.0};
    bool started_{false};
};

} // namespace var16_sau
