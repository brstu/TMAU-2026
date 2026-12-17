/**
 * @file pid.hpp
 * @brief Дискретный ПИД-регулятор (скоростной алгоритм) с ограничением выхода.
 */
#pragma once


/// @brief Коэффициенты ПИД-регулятора.
struct PidGains {
    double kp = 0.0;   ///< пропорциональный коэффициент Kp
    double ki = 0.0;   ///< интегральный коэффициент Ki
    double kd = 0.0;   ///< дифференциальный коэффициент Kd
};

/**
 * @brief Коэффициенты по умолчанию, подобранные для каждого объекта (см. doc/readme.md).
 * @param modelChoice номер модели: 1 - Model 1.6, 2 - Model 2.10, 3 - Model 3.4
 */
PidGains defaultGains(int modelChoice);


/**
 * @brief Дискретный ПИД-регулятор.
 *
 * Реализует
 * @f[ \Delta u_\tau = K_p (e_\tau - e_{\tau-1}) + K_i e_\tau \Delta t
 *     + \frac{K_d}{\Delta t} (e_\tau - 2 e_{\tau-1} + e_{\tau-2}), \qquad
 *     u_\tau = u_{\tau-1} + \Delta u_\tau @f]
 *
 * Управляющий сигнал ограничивается диапазоном [uMin, uMax] (лимиты исполнительного
 * устройства). Так как в скоростном алгоритме новое значение строится от уже
 * ограниченного u(t-1), интегральная составляющая не накапливается сверх лимита
 * (anti-windup).
 */
class PidController {
public:
    /**
     * @param gains коэффициенты Kp, Ki, Kd
     * @param dt шаг квантования, должен быть больше нуля
     * @param uMin нижний предел управляющего сигнала
     * @param uMax верхний предел управляющего сигнала, не меньше uMin
     * @throws std::invalid_argument если dt <= 0 или uMin > uMax
     */
    PidController(const PidGains& gains, double dt, double uMin, double uMax);

    /**
     * @brief Вычисляет управляющее воздействие для текущей ошибки.
     * @param error ошибка регулирования e = g - y
     * @return ограниченный управляющий сигнал u
     */
    double update(double error);

    /// @brief Последнее выданное значение u.
    double output() const { return u_; }

    /// @brief Сбрасывает внутреннее состояние (u, e(t-1), e(t-2)) в ноль.
    void reset();

private:
    PidGains gains_;
    double dt_;
    double uMin_;
    double uMax_;
    double u_ = 0.0;    // u[t-1]
    double e1_ = 0.0;   // e[t-1]
    double e2_ = 0.0;   // e[t-2]
};
