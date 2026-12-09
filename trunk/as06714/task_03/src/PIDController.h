/**
 * @file PIDController.h
 * @brief Дискретный ПИД-регулятор в рекуррентной (инкрементной) форме.
 *
 * Практическая работа №3, вариант 7, группа АС-67, Никитин В. Н.
 */
#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

#include <limits>

/**
 * @brief Коэффициенты ПИД-регулятора в параллельной форме.
 *
 * Закон управления: \f$u(t) = K_p e(t) + K_i \int_0^t e\,d\tau + K_d \dot e(t)\f$.
 */
struct PidGains {
    double kp = 0.0; ///< пропорциональный коэффициент \f$K_p\f$
    double ki = 0.0; ///< интегральный коэффициент \f$K_i\f$
    double kd = 0.0; ///< дифференциальный коэффициент \f$K_d\f$
};

/**
 * @brief Дискретный ПИД-регулятор (алгоритм скорости).
 *
 * На каждом такте вычисляется приращение управления
 * \f[
 *   \Delta u_k = K_p (e_k - e_{k-1}) + K_i e_k \Delta t
 *              + \frac{K_d}{\Delta t}(e_k - 2e_{k-1} + e_{k-2})
 *              = q_0 e_k + q_1 e_{k-1} + q_2 e_{k-2},
 * \f]
 * после чего \f$u_k = \mathrm{sat}(u_{k-1} + \Delta u_k)\f$.
 *
 * Функция \f$\mathrm{sat}\f$ ограничивает сигнал физическими пределами
 * исполнительного устройства \f$[u_{min}, u_{max}]\f$. В памяти хранится уже
 * ограниченное значение \f$u_{k-1}\f$, поэтому интегральная составляющая не
 * накапливается, пока актуатор находится в насыщении (anti-windup).
 */
class PIDController {
public:
    /// Значение «без ограничения» для пределов актуатора
    static constexpr double kNoLimit = std::numeric_limits<double>::infinity();

    /**
     * @brief Создаёт регулятор.
     * @param gains коэффициенты \f$K_p, K_i, K_d\f$
     * @param dt    такт квантования \f$\Delta t > 0\f$
     * @param uMin  нижний предел управляющего сигнала
     * @param uMax  верхний предел управляющего сигнала
     * @throw std::invalid_argument если \f$\Delta t \le 0\f$ или \f$u_{min} > u_{max}\f$
     */
    PIDController(const PidGains& gains, double dt,
                  double uMin = -kNoLimit, double uMax = kNoLimit);

    /**
     * @brief Регулятор по классическим параметрам \f$K, T, T_D\f$.
     *
     * \f$K_p = K\f$, \f$K_i = K / T\f$, \f$K_d = K T_D\f$.
     * Значение \f$T \le 0\f$ означает отсутствие интегральной составляющей
     * (\f$T \to \infty\f$).
     *
     * @param k   коэффициент передачи \f$K\f$
     * @param ti  постоянная интегрирования \f$T\f$
     * @param td  постоянная дифференцирования \f$T_D\f$
     * @param t0  такт квантования \f$T_0\f$
     * @param uMin нижний предел управляющего сигнала
     * @param uMax верхний предел управляющего сигнала
     * @return настроенный регулятор
     */
    static PIDController fromClassic(double k, double ti, double td, double t0,
                                     double uMin = -kNoLimit, double uMax = kNoLimit);

    /**
     * @brief Один такт регулятора.
     * @param error текущая ошибка регулирования \f$e_k = w_k - y_k\f$
     * @return управляющее воздействие \f$u_k\f$ с учётом ограничений
     */
    double update(double error);

    /**
     * @brief Сбрасывает память регулятора.
     * @param initialOutput начальное значение \f$u_{-1}\f$ (обрезается по пределам)
     */
    void reset(double initialOutput = 0.0);

    /// Последнее выданное управляющее воздействие
    double output() const { return u_; }

    /// true, если на последнем такте сработало ограничение сигнала
    bool saturated() const { return saturated_; }

    /// Коэффициенты регулятора
    const PidGains& gains() const { return gains_; }

    /// Такт квантования
    double dt() const { return dt_; }

    /// Нижний предел сигнала
    double uMin() const { return uMin_; }

    /// Верхний предел сигнала
    double uMax() const { return uMax_; }

    /// \f$q_0 = K_p + K_i \Delta t + K_d / \Delta t\f$
    double q0() const { return q0_; }

    /// \f$q_1 = -K_p - 2 K_d / \Delta t\f$
    double q1() const { return q1_; }

    /// \f$q_2 = K_d / \Delta t\f$
    double q2() const { return q2_; }

private:
    double clamp(double value) const;

    PidGains gains_;
    double dt_;
    double uMin_;
    double uMax_;
    double q0_;
    double q1_;
    double q2_;
    double u_ = 0.0;     ///< \f$u_{k-1}\f$
    double e1_ = 0.0;    ///< \f$e_{k-1}\f$
    double e2_ = 0.0;    ///< \f$e_{k-2}\f$
    bool saturated_ = false;
};

#endif // PID_CONTROLLER_H
