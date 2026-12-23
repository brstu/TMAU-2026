#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

#include <algorithm>
#include <cmath>
#include <stdexcept>

/** @brief Коэффициенты позиционного ПИД-регулятора и ограничения актуатора. */
struct PIDParameters {
    double kp = 1.0; ///< Пропорциональный коэффициент.
    double ki = 0.5; ///< Интегральный коэффициент.
    double kd = 0.15; ///< Дифференциальный коэффициент.
    double uMin = -10.0; ///< Нижний предел управляющего сигнала.
    double uMax = 10.0; ///< Верхний предел управляющего сигнала.
};

/**
 * @brief Дискретный параллельный ПИД-регулятор с anti-windup.
 * @details I(k)=I(k-1)+Ki*e(k)*dt. D(k)=Kd*(e(k)-e(k-1))/dt.
 * При достижении предела интегратор ограничивается; далее не накапливает ошибку, усиливающую насыщение.
 * На первом шаге D=0, чтобы избежать искусственного дифференциального броска.
 */
class PIDController {
    PIDParameters p_;
    double integral_ = 0.0;
    double previousError_ = 0.0;
    bool first_ = true;

public:
    /** @brief Создаёт регулятор и проверяет диапазоны параметров. */
    explicit PIDController(const PIDParameters& p = {}) : p_(p) {
        if (!std::isfinite(p.kp) || !std::isfinite(p.ki) || !std::isfinite(p.kd) ||
            !std::isfinite(p.uMin) || !std::isfinite(p.uMax) ||
            p.kp < 0 || p.ki < 0 || p.kd < 0 || p.uMin >= p.uMax)
            throw std::invalid_argument("Invalid PID parameters");
    }

    /** @brief Очищает накопленную ошибку и историю регулятора. */
    void reset() {
        integral_ = 0.0;
        previousError_ = 0.0;
        first_ = true;
    }

    /**
     * @brief Вычисляет воздействие по текущей ошибке.
     * @param error Разность g-y до очередного шага объекта.
     * @param dt Положительный период квантования.
     * @return Управляющий сигнал в пределах [uMin,uMax].
     */
    double update(double error, double dt) {
        if (!std::isfinite(error) || !std::isfinite(dt) || dt <= 0)
            throw std::invalid_argument("Invalid error or time step");
        const double p = p_.kp * error;
        const double d = first_ ? 0.0 : p_.kd * (error - previousError_) / dt;
        const double deltaI = p_.ki * error * dt;
        const double candidate = integral_ + deltaI;
        const double candidateU = p + candidate + d;
        if (!std::isfinite(candidateU) || !std::isfinite(candidate))
            throw std::overflow_error("PID arithmetic overflow");

        const double base = p + integral_ + d;
        if (!std::isfinite(base)) throw std::overflow_error("PID arithmetic overflow");
        // Retain only the part of deltaI that fits within the actuator range.
        // If P+D already exceeds the limit, freeze integration in that direction.
        if (candidateU > p_.uMax && deltaI > 0.0)
            integral_ += std::min(deltaI, std::max(0.0, p_.uMax - base));
        else if (candidateU < p_.uMin && deltaI < 0.0)
            integral_ += std::max(deltaI, std::min(0.0, p_.uMin - base));
        else
            integral_ = candidate;

        const double u = p + integral_ + d;
        if (!std::isfinite(u)) throw std::overflow_error("PID arithmetic overflow");
        previousError_ = error;
        first_ = false;
        return std::clamp(u, p_.uMin, p_.uMax);
    }

    /** @brief Текущее интегральное слагаемое Ki*sum(e*dt). */
    double integral() const { return integral_; }
    /** @brief Параметры регулятора. */
    const PIDParameters& parameters() const { return p_; }
};
#endif
