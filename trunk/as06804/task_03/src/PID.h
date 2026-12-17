#ifndef TASK03_PID_H
#define TASK03_PID_H

/**
 * @file PID.h
 * @brief Дискретный ПИД-регулятор в позиционной форме с anti-windup.
 */

/**
 * @class PID
 * @brief Позиционный ПИД-закон с ограничением выхода и anti-windup.
 *
 * Закон регулирования:
 * @f[
 *   u(k) = K_p e(k) + K_i \sum_{i=0}^{k} e(i)\,\Delta t
 *        + K_d \frac{e(k)-e(k-1)}{\Delta t},
 * @f]
 * где @f$e(k)=w(k)-y(k)@f$.
 *
 * Выход ограничен интервалом @f$[u_{min},u_{max}]@f$. При насыщении
 * приращение интеграла откатывается, поэтому интегральная сумма не
 * «раскручивается» (anti-windup).
 */
class PID {
private:
    double Kp;             ///< пропорциональный коэффициент.
    double Ki;             ///< интегральный коэффициент.
    double Kd;             ///< дифференциальный коэффициент.
    double dt;             ///< шаг квантования @f$\Delta t@f$.
    double min_u;          ///< нижний предел управления.
    double max_u;          ///< верхний предел управления.
    double prev_error = 0.0; ///< предыдущая ошибка @f$e(k-1)@f$.
    double integral = 0.0;   ///< накопленная интегральная сумма.

public:
    /**
     * @brief Создаёт регулятор и проверяет параметры.
     * @param Kp_ пропорциональный коэффициент.
     * @param Ki_ интегральный коэффициент.
     * @param Kd_ дифференциальный коэффициент.
     * @param dt_ шаг квантования, @f$\Delta t > 0@f$.
     * @param min_u_ нижний предел управления.
     * @param max_u_ верхний предел управления, @f$min_u \le max_u@f$.
     * @throw std::invalid_argument если параметры недопустимы.
     */
    PID(double Kp_, double Ki_, double Kd_, double dt_,
        double min_u_ = -100.0, double max_u_ = 100.0);

    /**
     * @brief Сбрасывает память регулятора.
     *
     * Обнуляются предыдущая ошибка и интегральная сумма. Коэффициенты
     * и пределы сохраняются.
     */
    void reset();

    /**
     * @brief Один такт регулятора.
     * @param setpoint уставка @f$w(k)@f$.
     * @param current_value текущий выход объекта @f$y(k)@f$.
     * @return управление @f$u(k)@f$, ограниченное @f$[u_{min},u_{max}]@f$.
     */
    double compute(double setpoint, double current_value);

    /// @return пропорциональный коэффициент @f$K_p@f$.
    double getKp() const { return Kp; }

    /// @return интегральный коэффициент @f$K_i@f$.
    double getKi() const { return Ki; }

    /// @return дифференциальный коэффициент @f$K_d@f$.
    double getKd() const { return Kd; }

    /// @return шаг квантования @f$\Delta t@f$.
    double getDt() const { return dt; }

    /// @return текущая накопленная интегральная сумма (для тестов).
    double getIntegral() const { return integral; }
};

#endif // TASK03_PID_H
