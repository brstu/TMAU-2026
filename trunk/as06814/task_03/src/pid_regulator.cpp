/**
 * @file pid_regulator.cpp
 * @brief Реализация дискретного инкрементного ПИД-регулятора с ограничением управляющего сигнала.
 */

#include "pid_regulator.h"
#include <algorithm>
#include <cmath>

PidRegulator::PidRegulator(double kp, double ki, double kd, double dt)
    : kp_(kp), ki_(ki), kd_(kd), dt_(dt) {}

double PidRegulator::compute(double setpoint, double measurement) {
    // Проверка корректности входных данных
    if (!std::isfinite(setpoint) || !std::isfinite(measurement)) {
        return u_prev_;
    }
    if (!std::isfinite(dt_) || dt_ <= 0.0) {
        return u_prev_;
    }

    const double errCurr = setpoint - measurement;
    const double pDelta = kp_ * (errCurr - e_prev1_);
    const double iDelta = ki_ * errCurr * dt_;
    const double dDelta = (kd_ / dt_) * (errCurr - 2.0 * e_prev1_ + e_prev2_);

    const double rawControl = u_prev_ + pDelta + iDelta + dDelta;
    const double clampedControl = std::clamp(rawControl, u_min_, u_max_);

    // Обновление истории ошибок и управляющего сигнала
    e_prev2_ = e_prev1_;
    e_prev1_ = errCurr;
    u_prev_ = clampedControl;

    return clampedControl;
}

void PidRegulator::reset() {
    // Сброс внутренних состояний
    u_prev_ = 0.0;
    e_prev1_ = 0.0;
    e_prev2_ = 0.0;
}

void PidRegulator::setLimits(double u_min, double u_max) {
    // Установка границ насыщения
    u_min_ = u_min;
    u_max_ = u_max;
}