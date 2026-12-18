#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

/**
 * @file PIDController.h
 * @brief Дискретный ПИД-регулятор с ограничением управляющего сигнала.
 */

/**
 * @brief Реализует ПИД-регулятор позиционного типа.
 *
 * Управляющее воздействие рассчитывается по формуле
 * u = Kp*e + Ki*integral + Kd*derivative.
 * Для предотвращения насыщения интегратора используется anti-windup.
 */
class PIDController {
public:
    /** @brief Создаёт регулятор с заданными коэффициентами и пределами. */
    PIDController(double kp, double ki, double kd,
                  double minOutput = -5.0, double maxOutput = 5.0);

    /** @brief Рассчитывает управляющее воздействие на очередном шаге. */
    double calculate(double setpoint, double measurement, double deltaT);

    /** @brief Сбрасывает накопленную ошибку и предыдущее значение ошибки. */
    void reset();

    /** @brief Возвращает текущую ошибку регулирования. */
    double error() const;

private:
    double kp_;
    double ki_;
    double kd_;
    double minOutput_;
    double maxOutput_;
    double integral_ = 0.0;
    double previousError_ = 0.0;
    bool firstStep_ = true;
    double currentError_ = 0.0;
};

#endif
