#pragma once

/**
 * @file PidController.h
 * @brief Дискретный ПИД-регулятор с ограничением выхода и защитой от
 *        интегрального насыщения (anti-windup).
 */

/// Коэффициенты регулятора.
struct PidGains {
    double kp = 0.0;  ///< Пропорциональный коэффициент.
    double ki = 0.0;  ///< Интегральный коэффициент.
    double kd = 0.0;  ///< Дифференциальный коэффициент.
};

/**
 * @brief Позиционный ПИД-регулятор.
 *
 * Закон управления:
 * @f[ u = K_p e + K_i \sum e \Delta t + K_d \frac{e - e_{prev}}{\Delta t} @f]
 *
 * Выход ограничен интервалом [uMin, uMax]. Если выход упирается в границу,
 * интегральная сумма не накапливается в том же направлении (anti-windup).
 */
class PidController {
public:
    /**
     * @param gains Коэффициенты Kp, Ki, Kd.
     * @param dt Шаг дискретизации.
     * @param uMin Нижняя граница управления.
     * @param uMax Верхняя граница управления.
     */
    PidController(PidGains gains, double dt, double uMin, double uMax);

    /// Сбросить внутреннее состояние (интеграл и предыдущую ошибку).
    void reset();

    /**
     * @brief Один шаг регулирования.
     * @param setpoint Заданное значение.
     * @param measured Измеренное значение выхода.
     * @return Управляющее воздействие с учётом ограничений.
     */
    double update(double setpoint, double measured);

    /// Накопленная интегральная сумма (без коэффициента Ki).
    double integral() const { return integral_; }

    /// Ошибка на предыдущем шаге.
    double previousError() const { return previousError_; }

    /// Последнее выданное управление.
    double lastOutput() const { return lastOutput_; }

    const PidGains& gains() const { return gains_; }

private:
    PidGains gains_;
    double dt_;
    double uMin_;
    double uMax_;

    double integral_ = 0.0;
    double previousError_ = 0.0;
    double lastOutput_ = 0.0;
    bool hasPrevious_ = false;
};
