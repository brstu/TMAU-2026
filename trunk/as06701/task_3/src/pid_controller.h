#pragma once

/**
 * @file pid_controller.h
 * @brief Дискретный ПИД-регулятор с anti-windup и ограничением выхода.
 */

#include <algorithm>
#include <stdexcept>

/**
 * @brief Дискретный ПИД-регулятор (позиционный алгоритм).
 *
 * Уравнение на шаге @f$k@f$:
 * @f[
 *   u_k = K_p e_k + K_i \sum_{i=0}^{k} e_i \Delta t
 *              + K_d \frac{e_k - e_{k-1}}{\Delta t},
 * @f]
 * где @f$e_k = r_k - y_k@f$ — ошибка регулирования.
 *
 * Реализованы:
 * - **Anti-windup** — условное интегрирование: пока выход насыщен
 *   и ошибка «толкает» дальше в насыщение, интеграл не накапливается.
 * - **Ограничение выхода** — @f$u_k \in [u_{\min}, u_{\max}]@f$.
 *
 * @note Класс не знает про конкретный объект — это чистый регулятор.
 */
class PIDController {
public:
    /**
     * @brief Параметры регулятора.
     */
    struct Params {
        double kp = 1.0;      ///< Пропорциональный коэффициент @f$K_p@f$.
        double ki = 0.0;      ///< Интегральный коэффициент @f$K_i@f$.
        double kd = 0.0;      ///< Дифференциальный коэффициент @f$K_d@f$.
        double dt = 0.1;      ///< Шаг квантования @f$\Delta t@f$, с.
        double uMin = -1e9;   ///< Нижний предел управления.
        double uMax =  1e9;   ///< Верхний предел управления.
    };

    /**
     * @brief Конструктор.
     * @param p Параметры регулятора.
     * @throw std::invalid_argument если @ref Params::dt <= 0.
     */
    explicit PIDController(const Params& p) : p_(p) {
        if (p_.dt <= 0.0) {
            throw std::invalid_argument("PIDController: dt must be > 0");
        }
    }

    /// @brief Сбросить внутреннее состояние в начальное.
    void reset() noexcept {
        ePrev_ = 0.0;
        integral_ = 0.0;
        lastE_ = 0.0;
        lastU_ = 0.0;
        initialized_ = false;
    }

    /**
     * @brief Один шаг регулирования.
     * @param setpoint Заданное значение @f$r_k@f$.
     * @param y Текущий выход объекта @f$y_k@f$.
     * @return Управляющее воздействие @f$u_k@f$ (с учётом ограничений).
     */
    double step(double setpoint, double y) {
        const double e = setpoint - y;
        const double deriv = initialized_ ? (e - ePrev_) / p_.dt : 0.0;

        // Условное интегрирование (anti-windup).
        const double uTest = p_.kp * e + p_.ki * integral_ + p_.kd * deriv;
        const bool blockIntegral =
        (uTest >= p_.uMax && e > 0.0) ||
        (uTest <= p_.uMin && e < 0.0);
        if (!blockIntegral) {
            integral_ += e * p_.dt;
        }

        double u = p_.kp * e + p_.ki * integral_ + p_.kd * deriv;
        u = std::clamp(u, p_.uMin, p_.uMax);

        ePrev_ = e;
        lastE_ = e;
        lastU_ = u;
        initialized_ = true;
        return u;
    }

    /// @brief Последняя ошибка @f$e_{k}@f$.
    [[nodiscard]] double lastError() const noexcept { return lastE_; }

    /// @brief Последнее управляющее воздействие @f$u_{k}@f$.
    [[nodiscard]] double lastOutput() const noexcept { return lastU_; }

    /// @brief Текущие параметры.
    [[nodiscard]] const Params& params() const noexcept { return p_; }

private:
    Params p_;                ///< Параметры.
    double ePrev_ = 0.0;      ///< @f$e_{k-1}@f$.
    double integral_ = 0.0;   ///< Накопленная сумма @f$\sum e_i \Delta t@f$.
    double lastE_ = 0.0;      ///< @f$e_k@f$ для диагностики.
    double lastU_ = 0.0;      ///< @f$u_k@f$ для диагностики.
    bool   initialized_ = false; ///< Был ли хотя бы один шаг.
};
