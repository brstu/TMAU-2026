/**
 * @file PIDController.h
 * @brief Дискретный ПИД-регулятор (инкрементальная форма).
 */
#pragma once
#include <algorithm>

/**
 * @class PIDController
 * @brief Реализует алгоритм управления с защитой от интегрального насыщения (anti-windup).
 */
class PIDController {
public:
    PIDController(double Kp, double Ki, double Kd, double dt, double u_min, double u_max);
    
    /**
     * @brief Вычисляет новое управляющее воздействие.
     * @param setpoint Заданное значение (уставка).
     * @param measured Текущее значение с объекта.
     * @return Управляющий сигнал (ограниченный u_min и u_max).
     */
    double update(double setpoint, double measured);
    void reset();

private:
    double Kp_, Ki_, Kd_, dt_;
    double u_min_, u_max_;
    double e_prev1_, e_prev2_;
    double u_prev_;
    bool is_first_;
};