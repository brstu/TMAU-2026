#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

/**
 * @brief Параметры дискретного ПИД-регулятора.
 *
 * Ограничения minimum / maximum описывают пределы актуатора
 * и используются для anti-windup.
 */
struct PidParameters {
    double kp = 1.0;         ///< Пропорциональный коэффициент.
    double ki = 0.1;         ///< Интегральный коэффициент.
    double kd = 0.0;         ///< Дифференциальный коэффициент.
    double minimum = -100.0; ///< Нижний предел u.
    double maximum = 100.0;  ///< Верхний предел u.
};

/**
 * @brief Дискретный ПИД-регулятор (позиционная форма).
 *
 * Расчёт на каждом шаге:
 *   e(k) = setpoint − measured
 *   I(k) = I(k−1) + e(k)·Δt
 *   D(k) = (e(k) − e(k−1)) / Δt
 *   u(k) = Kp·e(k) + Ki·I(k) + Kd·D(k)
 *
 * Выход ограничивается [minimum, maximum]. При насыщении
 * интегральная сумма откатывается (anti-windup).
 */
class PIDController {
public:
    /// @param p Параметры регулятора.
    /// @throws std::invalid_argument если kp/ki/kd < 0 или minimum ≥ maximum.
    explicit PIDController(const PidParameters& p);

    /**
     * @brief Вычислить новое управление.
     * @param setpoint Задание w.
     * @param measured Текущий выход объекта y.
     * @param dt Шаг квантования Δt (> 0).
     * @return Управление u ∈ [minimum, maximum].
     * @throws std::invalid_argument если dt ≤ 0.
     */
    double calculate(double setpoint, double measured, double dt);

    /// @brief Сбросить внутреннее состояние (перед новой симуляцией).
    void reset();

    double getKp() const { return parameters_.kp; }
    double getKi() const { return parameters_.ki; }
    double getKd() const { return parameters_.kd; }
    double getMin() const { return parameters_.minimum; }
    double getMax() const { return parameters_.maximum; }

private:
    PidParameters parameters_;
    double integral_ = 0.0;
    double previousError_ = 0.0;
    bool initialized_ = false;
};

#endif