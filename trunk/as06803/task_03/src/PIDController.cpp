/**
 * @file PIDController.cpp
 * @brief Вычисление составляющих ПИД и условное интегрирование.
 */

#include "PIDController.h"

#include <algorithm>
#include <stdexcept>

PIDController::PIDController(double kp, double ki, double kd,
    double minOutput, double maxOutput)
    : kp_(kp),
    ki_(ki),
    kd_(kd),
    minOutput_(minOutput),
    maxOutput_(maxOutput) {

    if (minOutput_ >= maxOutput_) {
        throw std::invalid_argument("Некорректные пределы управляющего сигнала.");
    }
}

double PIDController::calculate(double setpoint, double measurement, double deltaT) {
    if (deltaT <= 0.0) {
        throw std::invalid_argument("Шаг моделирования должен быть больше нуля.");
    }

    // Обратная связь: положительная ошибка означает, что измеренный
    // выход меньше заданного; отрицательная ошибка имеет обратный смысл.
    currentError_ = setpoint - measurement;

    // Дифференциальная составляющая определяется конечной разностью.
    // Первый отсчёт не имеет предшествующего измерения, поэтому производная равна нулю.
    double derivative = 0.0;
    if (!firstStep_) {
        derivative = (currentError_ - previousError_) / deltaT;
    }

    // Интеграл ошибки аппроксимируется методом прямоугольников; сначала рассматривается кандидат.
    const double candidateIntegral = integral_ + currentError_ * deltaT;

    // Предварительное управление позволяет определить возможное насыщение актуатора.
    const double candidateOutput =
        kp_ * currentError_ + ki_ * candidateIntegral + kd_ * derivative;

    const double limitedOutput =
        std::clamp(candidateOutput, minOutput_, maxOutput_);

    // Anti-windup: интеграл обновляется при отсутствии насыщения либо когда
    // знак ошибки соответствует выходу из насыщения. Иначе сохраняется старая сумма.
    // Это не позволяет интегральной составляющей без необходимости накапливаться.
    if (const bool canIntegrate =
        candidateOutput == limitedOutput ||
        (candidateOutput > maxOutput_ && currentError_ < 0.0) ||
        (candidateOutput < minOutput_ && currentError_ > 0.0);
        canIntegrate) {

        integral_ = candidateIntegral;
    }

    // После выбора интегральной суммы пересчитывается итоговая позиционная формула ПИД.
    const double calculatedOutput =
        kp_ * currentError_ + ki_ * integral_ + kd_ * derivative;

    const double output =
        std::clamp(calculatedOutput, minOutput_, maxOutput_);

    // Состояние запоминается только после расчёта текущего управляющего воздействия.
    previousError_ = currentError_;
    firstStep_ = false;

    return output;
}

// Новый эксперимент не должен зависеть от накопленной ошибки предыдущего запуска.
void PIDController::reset() {
    integral_ = 0.0;
    previousError_ = 0.0;
    currentError_ = 0.0;
    firstStep_ = true;
}

double PIDController::error() const {
    return currentError_;
}
