/**
 * @file pid.h
 * @brief Дискретный ПИД-регулятор с anti-windup и ограничением выхода.
 */

#ifndef PID_H
#define PID_H

#include <string>

/**
 * @brief Параметры настройки ПИД-регулятора.
 */
struct PIDConfig {
    double Kp = 1.0;      ///< Пропорциональный коэффициент.
    double Ki = 0.0;      ///< Интегральный коэффициент.
    double Kd = 0.0;      ///< Дифференциальный коэффициент.
    double dt = 0.1;      ///< Шаг квантования T0.
    double uMin = 0.0;    ///< Нижняя граница управления.
    double uMax = 10.0;   ///< Верхняя граница управления.
};

/**
 * @brief Дискретный ПИД-регулятор (позиционная форма с anti-windup).
 */
class PIDController {
private:
    PIDConfig config;
    double integral = 0.0;
    double prevError = 0.0;
    double lastOutput = 0.0;
    bool firstStep = true;

public:
    /**
     * @brief Создать регулятор с заданными параметрами.
     */
    explicit PIDController(const PIDConfig& cfg);

    /**
     * @brief Сбросить внутреннее состояние регулятора.
     */
    void reset();

    /**
     * @brief Вычислить управляющее воздействие.
     * @param setpoint Заданное значение w(tau).
     * @param measured Измеренное значение y(tau).
     * @return Управляющее воздействие u(tau) с учётом ограничений.
     */
    double compute(double setpoint, double measured);

    /**
     * @brief Получить текущую конфигурацию.
     */
    const PIDConfig& getConfig() const { return config; }

    /**
     * @brief Получить последнее управляющее воздействие.
     */
    double output() const { return lastOutput; }
};

#endif