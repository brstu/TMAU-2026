#pragma once

/**
 * @file PID.h
 * @brief Дискретный ПИД-регулятор в позиционной форме с anti-windup.
 *
 * Закон регулирования:
 * @f[ u(k) = K_p e(k) + K_i \sum_{i=0}^{k} e(i)\,dt
 *           + K_d \frac{e(k)-e(k-1)}{dt} @f]
 * где @f$e(k)=w(k)-y(k)@f$.
 *
 * Ограничение выхода [uMin, uMax]; anti-windup — при насыщении
 * интеграл не накапливается (откатывается на текущий шаг).
 */

class PID
{
private:
    double Kp;
    double Ki;
    double Kd;
    double dt;
    double min_u;
    double max_u;
    double prev_error  = 0.0;
    double prev_error2 = 0.0;
    double integral    = 0.0;

public:
    /**
     * @param Kp_ пропорциональный коэффициент.
     * @param Ki_ интегральный коэффициент.
     * @param Kd_ дифференциальный коэффициент.
     * @param dt_ шаг квантования (dt > 0).
     * @param min_u_ нижний предел u.
     * @param max_u_ верхний предел u.
     */
    PID(double Kp_, double Ki_, double Kd_, double dt_,
        double min_u_ = -100.0, double max_u_ = 100.0);

    /// @brief Сброс памяти регулятора.
    void reset();

    /**
     * @brief Один такт регулятора.
     * @param setpoint уставка w(k).
     * @param current_value текущий выход y(k).
     * @return u(k), ограниченное [min_u, max_u].
     */
    double compute(double setpoint, double current_value);

    double getKp() const { return Kp; }
    double getKi() const { return Ki; }
    double getKd() const { return Kd; }
    double getDt() const { return dt; }
};