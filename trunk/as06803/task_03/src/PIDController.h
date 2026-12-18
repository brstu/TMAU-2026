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
    /**
     * @brief Создаёт регулятор с заданными коэффициентами и пределами.
     * @param kp Коэффициент пропорциональной составляющей.
     * @param ki Коэффициент интегральной составляющей.
     * @param kd Коэффициент дифференциальной составляющей.
     * @param minOutput Нижняя граница исполнительного устройства.
     * @param maxOutput Верхняя граница исполнительного устройства.
     * @throws std::invalid_argument Если нижняя граница не меньше верхней.
     */
    PIDController(double kp, double ki, double kd,
                  double minOutput = -5.0, double maxOutput = 5.0);

    /**
     * @brief Рассчитывает управление на очередном такте обратной связи.
     * @param setpoint Требуемый выход объекта (уставка).
     * @param measurement Измеренное текущее значение выхода.
     * @param deltaT Положительный шаг квантования.
     * @return Управляющее воздействие с учётом физических ограничений.
     * @throws std::invalid_argument Если шаг не положителен.
     */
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
    double integral_ = 0.0; ///< Накопленная интегральная сумма ошибки.
    double previousError_ = 0.0; ///< Ошибка предыдущего такта для конечной разности.
    bool firstStep_ = true; ///< На первом такте производная принимается равной нулю.
    double currentError_ = 0.0; ///< Последнее вычисленное рассогласование.
};

#endif
