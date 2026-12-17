#ifndef PIDCONTROLLER_H
#define PIDCONTROLLER_H

/**
 * @brief Дискретный PID-регулятор с защитой anti-windup.
 *
 * Используется метод условного интегрирования
 * (Conditional Integration).
 */
class PIDController {
private:
    double Kp; ///< Пропорциональный коэффициент.
    double Ki; ///< Интегральный коэффициент.
    double Kd; ///< Дифференциальный коэффициент.

    double dt; ///< Шаг дискретизации.
    double uMin; ///< Минимальное управляющее воздействие.
    double uMax; ///< Максимальное управляющее воздействие.

    double previousError = 0.0; ///< Ошибка на предыдущем шаге.
    double previousPreviousError = 0.0; ///< Ошибка на шаге перед предыдущим.

    double controlSignal = 0.0; ///< Текущее управляющее воздействие.

public:
    /**
     * @brief Создаёт PID-регулятор с заданными параметрами.
     */
    PIDController(double kp, double ki, double kd,
                  double timeStep,
                  double minControl, double maxControl);

    /**
     * @brief Рассчитывает управляющий сигнал.
     */
    double calculate(double setpoint, double measuredValue);

    /**
     * @brief Сбрасывает внутреннее состояние регулятора.
     */
    void reset();
};

#endif