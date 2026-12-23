/**
 * @file PidController.h
 * @brief Дискретный ПИД-регулятор (скоростной алгоритм) с ограничением выхода.
 */
#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

#include <limits>

/**
 * @brief Параметры ПИД-регулятора.
 */
struct PidParams {
    double kp = 0.0; ///< Пропорциональный коэффициент @f$K_p@f$.
    double ki = 0.0; ///< Интегральный коэффициент @f$K_i@f$.
    double kd = 0.0; ///< Дифференциальный коэффициент @f$K_d@f$.
    double dt = 1.0; ///< Шаг квантования @f$\Delta t > 0@f$.
    /// Нижний предел управляющего сигнала (физический предел актуатора).
    double uMin = -std::numeric_limits<double>::infinity();
    /// Верхний предел управляющего сигнала (физический предел актуатора).
    double uMax = std::numeric_limits<double>::infinity();
};

/**
 * @brief Дискретный ПИД-регулятор в скоростной (инкрементной) форме.
 *
 * Реализует
 * @f[ u_\tau = u_{\tau-1} + \Delta u_\tau, @f]
 * @f[ \Delta u_\tau = K_p (e_\tau - e_{\tau-1}) + K_i e_\tau \Delta t
 *     + \frac{K_d}{\Delta t}(e_\tau - 2e_{\tau-1} + e_{\tau-2}). @f]
 *
 * Эквивалентная запись через коэффициенты @f$q_0,q_1,q_2@f$:
 * @f$q_0 = K_p + K_i\Delta t + K_d/\Delta t@f$,
 * @f$q_1 = -K_p - 2K_d/\Delta t@f$, @f$q_2 = K_d/\Delta t@f$.
 *
 * **Anti-windup.** Выход ограничивается интервалом [uMin, uMax] *до* запоминания
 * @f$u_{\tau-1}@f$. Поскольку алгоритм скоростной и интегральной суммы
 * в нём нет, «накрутка» интегратора невозможна: при насыщении регулятор
 * начинает отрабатывать с границы, как только ошибка меняет знак.
 *
 * Регулятору достаточно хранить @f$u_{\tau-1}, e_{\tau-1}, e_{\tau-2}@f$.
 */
class PidController {
public:
    /**
     * @param params Параметры регулятора.
     * @throw std::invalid_argument если @c dt <= 0 или @c uMin > @c uMax.
     */
    explicit PidController(const PidParams& params);

    /**
     * @brief Вычислить управляющее воздействие для текущей ошибки.
     * @param error Ошибка регулирования @f$e_\tau = w_\tau - y_\tau@f$.
     * @return Управляющий сигнал @f$u_\tau@f$ (после ограничения).
     */
    double compute(double error);

    /// @brief Сбросить память регулятора (@f$u@f$ и прошлые ошибки = 0).
    void reset();

    /// @brief Последнее выданное управляющее воздействие.
    double lastOutput() const { return u_prev; }

    /// @brief Параметры, с которыми создан регулятор.
    const PidParams& params() const { return p; }

private:
    double clampOutput(double u) const;

    PidParams p;
    double u_prev = 0.0; ///< @f$u_{\tau-1}@f$
    double e_prev1 = 0.0; ///< @f$e_{\tau-1}@f$
    double e_prev2 = 0.0; ///< @f$e_{\tau-2}@f$
};

#endif // PID_CONTROLLER_H
