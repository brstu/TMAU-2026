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
    double Kp;                    ///< Пропорциональный коэффициент.
    double Ki;                    ///< Интегральный коэффициент.
    double Kd;                    ///< Дифференциальный коэффициент.

    double dt;                    ///< Шаг дискретизации.
    double uMin;                  ///< Минимальное управляющее воздействие.
    double uMax;                  ///< Максимальное управляющее воздействие.

    double previousError;         ///< Ошибка на предыдущем шаге.
    double previousPreviousError; ///< Ошибка на шаге перед предыдущим.

    double controlSignal;         ///< Текущее управляющее воздействие.

public:
    /**
     * @brief Создаёт PID-регулятор с заданными параметрами.
     * @param kp Пропорциональный коэффициент.
     * @param ki Интегральный коэффициент.
     * @param kd Дифференциальный коэффициент.
     * @param timeStep Шаг дискретизации.
     * @param minControl Минимальное управляющее воздействие.
     * @param maxControl Максимальное управляющее воздействие.
     */
    PIDController(double kp, double ki, double kd,
                  double timeStep,
                  double minControl, double maxControl);

    /**
     * @brief Рассчитывает управляющий сигнал.
     * @param setpoint Заданное значение.
     * @param measuredValue Измеренное значение.
     * @return Ограниченный управляющий сигнал.
     */
    double calculate(double setpoint, double measuredValue);

    /**
     * @brief Сбрасывает внутреннее состояние регулятора.
     */
    void reset();
};

#endif