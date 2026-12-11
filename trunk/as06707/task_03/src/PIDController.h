#pragma once

/**
 * @brief Дискретный ПИД-регулятор (позиционная форма).
 */
class PIDController {
private:
    double kp, ki, kd, dt;
    double u_min, u_max;
    double integral;
    double prev_err;

public:
    PIDController(double p, double i, double d, double step = 1.0, double min_u = -1000.0, double max_u = 1000.0);
    
    /**
     * @brief Вычисление управляющего воздействия.
     * @param target Задание (w).
     * @param current Текущее значение (y).
     * @return Управление (u).
     */
    double compute(double target, double current);
    
    void reset();
};