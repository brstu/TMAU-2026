#ifndef PID_REGULATOR_H
#define PID_REGULATOR_H

/**
 * @file pid_regulator.h
 * @brief Объявление класса дискретного инкрементного ПИД-регулятора.
 */

/**
 * @class PidRegulator
 * @brief Дискретный инкрементный ПИД-регулятор с ограничением выхода (Anti-windup).
 * @details Реализует рекуррентный алгоритм вычисления управляющего воздействия 
 *          с защитой от насыщения исполнительного механизма.
 */
class PidRegulator {
public:
    /**
     * @brief Конструктор регулятора.
     * @param kp Пропорциональный коэффициент.
     * @param ki Интегральный коэффициент.
     * @param kd Дифференциальный коэффициент.
     * @param dt Шаг квантования по времени.
     */
    PidRegulator(double kp, double ki, double kd, double dt);
    ~PidRegulator() = default;

    /**
     * @brief Вычисление управляющего воздействия на текущем шаге.
     * @param setpoint Задающее значение (уставка) w(tau).
     * @param measurement Измеренное значение выхода объекта y(tau).
     * @return Ограниченное управляющее воздействие u(tau).
     */
    double compute(double setpoint, double measurement);

    /**
     * @brief Сброс внутренних состояний регулятора (истории ошибок и управления) в ноль.
     */
    void reset();

    /**
     * @brief Установка физических ограничений актуатора.
     * @param u_min Минимальное значение управляющего сигнала.
     * @param u_max Максимальное значение управляющего сигнала.
     */
    void setLimits(double u_min, double u_max);

private:
    double kp_;
    double ki_;
    double kd_;
    double dt_;
    double e_prev1_ = 0.0;
    double e_prev2_ = 0.0;
    double u_prev_ = 0.0;
    double u_min_ = -100.0;
    double u_max_ = 100.0;
};

#endif // PID_REGULATOR_H