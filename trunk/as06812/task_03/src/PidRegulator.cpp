/**
 * @file PidRegulator.cpp
 * @brief Реализация инкрементного ПИД-регулятора с ограничением выхода.
 */

#include "PidRegulator.h"

PidRegulator::PidRegulator(const PidGains& gainsVal, double sampleTimeVal, const ControlLimits& limitsVal)
    : gains(gainsVal), sampleTime(sampleTimeVal), limits(limitsVal)
{
}

// Вычисление управления на текущем шаге
double PidRegulator::compute(double setpoint, double output)
{
    double error = setpoint - output;

    // Приращение управления по инкрементной формуле
    double delta = gains.kp * (error - errorPrev)
        + gains.ki * error * sampleTime
        + gains.kd / sampleTime * (error - 2.0 * errorPrev + errorPrev2);

    // Накопление управления с ограничением актуатора
    control = clamp(control + delta);

    // Сдвиг истории ошибок
    errorPrev2 = errorPrev;
    errorPrev = error;

    return control;
}

void PidRegulator::reset()
{
    control = 0.0;
    errorPrev = 0.0;
    errorPrev2 = 0.0;
}

double PidRegulator::getLastControl() const
{
    return control;
}

PidGains PidRegulator::getGains() const
{
    return gains;
}

double PidRegulator::getSampleTime() const
{
    return sampleTime;
}

// Ограничение значения пределами актуатора
double PidRegulator::clamp(double value) const
{
    if (value < limits.min)
    {
        return limits.min;
    }
    if (value > limits.max)
    {
        return limits.max;
    }
    return value;
}