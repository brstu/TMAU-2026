#include "PIDController.h"

#include <stdexcept>

// ==========================================
// Конструктор PID-регулятора
// ==========================================

PIDController::PIDController(
    double kp, double ki, double kd,
    double timeStep,
    double minControl, double maxControl
)
    : Kp(kp),
      Ki(ki),
      Kd(kd),
      dt(timeStep),
      uMin(minControl),
      uMax(maxControl)
{
    if (dt <= 0.0) {
        throw std::invalid_argument(
            "Шаг времени должен быть больше нуля"
        );
    }

    if (uMin > uMax) {
        throw std::invalid_argument(
            "Некорректные ограничения управления"
        );
    }
}

// ==========================================
// Расчёт управляющего сигнала с anti-windup
// ==========================================

double PIDController::calculate(
    double setpoint,
    double measuredValue
)
{
    const double error = setpoint - measuredValue;

    // Пропорциональная составляющая
    const double proportional =
        Kp * (error - previousError);

    // Дифференциальная составляющая
    const double derivative =
        (Kd / dt) *
        (error - 2.0 * previousError
         + previousPreviousError);

    // Интегральная составляющая
    double integral = Ki * error * dt;

    // Сигнал без учёта интегральной составляющей
    const double baseControl =
        controlSignal + proportional + derivative;

    // ======================================
    // ANTI-WINDUP: условное интегрирование
    // ======================================

    const bool pushingUpperLimit =
        (baseControl >= uMax && integral > 0.0);

    if (const bool pushingLowerLimit =
            (baseControl <= uMin && integral < 0.0);
        pushingUpperLimit || pushingLowerLimit) {
        integral = 0.0;
    }

    // Итоговый управляющий сигнал
    double newControl = baseControl + integral;

    // Ограничение управления
    if (newControl > uMax) {
        newControl = uMax;
    }
    else if (newControl < uMin) {
        newControl = uMin;
    }

    // Сохраняем историю ошибок
    previousPreviousError = previousError;
    previousError = error;

    controlSignal = newControl;

    return controlSignal;
}

// ==========================================
// Сброс состояния PID-регулятора
// ==========================================

void PIDController::reset()
{
    previousError = 0.0;
    previousPreviousError = 0.0;
    controlSignal = 0.0;
}