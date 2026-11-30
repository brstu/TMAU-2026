/**
 * @file pid_regulator.hpp
 * @brief Объявление класса дискретного инкрементного ПИД-регулятора с ограничением сигнала (Anti-windup).
 */

#pragma once

#include <stdexcept>

namespace lab03 {

/**
 * @class RegulatorConfigError
 * @brief Исключение при некорректной настройке коэффициентов или ограничений ПИД-регулятора.
 */
class RegulatorConfigError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @struct PidGains
 * @brief Набор настроечных коэффициентов и границ насыщения регулятора.
 */
struct PidGains {
    double kp{1.0};        ///< Пропорциональный коэффициент усиления K_p.
    double ki{0.0};        ///< Интегральный коэффициент усиления K_i (0 отключает И-составляющую).
    double kd{0.0};        ///< Дифференциальный коэффициент усиления K_d (0 отключает Д-составляющую).
    double uMin{-100.0};   ///< Нижний предел выходного управляющего сигнала актуатора.
    double uMax{100.0};    ///< Верхний предел выходного управляющего сигнала актуатора.
};

/**
 * @class IncrementalPid
 * @brief Дискретный рекуррентный (инкрементный) ПИД-регулятор с ограничением выхода (clamping anti-windup).
 * @details Реализует разностный закон управления:
 *          du(tau) = Kp * (e(tau) - e(tau-1)) + Ki * e(tau) * dt + (Kd / dt) * (e(tau) - 2*e(tau-1) + e(tau-2)),
 *          u(tau)  = clamp(u(tau-1) + du(tau), uMin, uMax).
 */
class IncrementalPid {
public:
    /**
     * @brief Создаёт экземпляр регулятора с заданными параметрами.
     * @param gains Структура коэффициентов Kp, Ki, Kd и пределов насыщения [uMin, uMax].
     * @throws RegulatorConfigError Если коэффициенты не конечны или uMin >= uMax.
     */
    explicit IncrementalPid(const PidGains& gains);

    /**
     * @brief Вычисляет управляющее воздействие на текущем такте по заданию и выходу объекта.
     * @param setpoint Требуемое значение регулируемой величины w(tau).
     * @param measuredOutput Текущее измеренное значение выхода объекта y(tau).
     * @param timeStep Шаг дискретизации по времени delta_t (> 0).
     * @return Ограниченный управляющий сигнал u(tau) в диапазоне [uMin, uMax].
     */
    double compute(double setpoint, double measuredOutput, double timeStep);

    /**
     * @brief Сбрасывает накопленное управление u(tau-1) и историю ошибок e(tau-1), e(tau-2).
     */
    void reset() noexcept;

    /**
     * @brief Возвращает текущие настроечные параметры регулятора.
     * @return Константная ссылка на структуру PidGains.
     */
    const PidGains& gains() const noexcept;

    /**
     * @brief Возвращает последнее сформированное управляющее воздействие.
     * @return Текущий сигнал u(tau).
     */
    double lastControl() const noexcept;

private:
    PidGains gains_;
    double prevControl_{0.0};
    double errPrev1_{0.0};
    double errPrev2_{0.0};
    bool hasHistory_{false};
};

} // namespace lab03
