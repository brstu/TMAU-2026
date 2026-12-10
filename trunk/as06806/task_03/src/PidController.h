/**
 * @file PidController.h
 * @brief Дискретный инкрементный (скоростной) ПИД-регулятор с Anti-windup.
 */

#pragma once

#include <limits>

/**
 * @struct PidGains
 * @brief Параметры настройки и ограничений дискретного ПИД-регулятора.
 */
struct PidGains {
    /** @brief Пропорциональный коэффициент Kp (или общий коэффициент передачи K). */
    double kp = 3.0;
    /** @brief Интегральный коэффициент Ki (Ki = K / T). */
    double ki = 4.0;
    /** @brief Дифференциальный коэффициент Kd (Kd = K * Td). */
    double kd = 0.25;
    /** @brief Шаг квантования по времени deltaT (T0 > 0). */
    double dt = 0.1;
    /** @brief Нижний предел исполнительного устройства (актуатора). */
    double uMin = -250.0;
    /** @brief Верхний предел исполнительного устройства (актуатора). */
    double uMax = 250.0;
    /** @brief Включение механизма подавления интегрального насыщения (Anti-windup). */
    bool antiWindup = true;
};

/**
 * @struct PidStepOutput
 * @brief Результат одного такта вычисления ПИД-регулятора.
 */
struct PidStepOutput {
    /** @brief Ошибка регулирования e(tau) = w(tau) - y(tau). */
    double error = 0.0;
    /** @brief Пропорциональное приращение deltaU_p. */
    double pIncrement = 0.0;
    /** @brief Интегральное приращение deltaU_i. */
    double iIncrement = 0.0;
    /** @brief Дифференциальное приращение deltaU_d. */
    double dIncrement = 0.0;
    /** @brief Итоговое управляющее воздействие u(tau) после ограничения. */
    double control = 0.0;
    /** @brief Флаг срабатывания ограничения актуатора uMin / uMax. */
    bool saturated = false;
};

/**
 * @class PidController
 * @brief Дискретный ПИД-регулятор в рекуррентной (инкрементной) форме.
 *
 * Реализует разностный закон управления:
 *   delta_u(t) = Kp*(e(t) - e(t-1)) + Ki*e(t)*dt + (Kd/dt)*(e(t) - 2*e(t-1) + e(t-2)),
 *   u(t) = clamp(u(t-1) + delta_u(t), uMin, uMax),
 * что эквивалентно коэффициентам q0, q1, q2 при описании через (K, T, Td).
 */
class PidController {
public:
    /**
     * @brief Создаёт ПИД-регулятор по заданным коэффициентам (Kp, Ki, Kd).
     * @param gains Структура коэффициентов, шага квантования и ограничений.
     * @throws std::invalid_argument Если dt <= 0, uMin > uMax или параметры не конечны.
     */
    explicit PidController(const PidGains& gains);

    /**
     * @brief Создаёт ПИД-регулятор из классических постоянных (K, T, Td).
     * @param k Общий коэффициент передачи K.
     * @param ti Постоянная интегрирования T (если <= 0 или бесконечна, Ki = 0).
     * @param td Постоянная дифференцирования Td.
     * @param dt Шаг квантования T0 (> 0).
     * @param uMin Нижнее ограничение актуатора.
     * @param uMax Верхнее ограничение актуатора.
     * @param antiWindup Включить Anti-windup.
     * @return Сконфигурированный экземпляр PidController.
     */
    static PidController fromTimeConstants(
        double k,
        double ti,
        double td,
        double dt,
        double uMin = -250.0,
        double uMax = 250.0,
        bool antiWindup = true
    );

    /**
     * @brief Вычисляет управляющий сигнал по заданию w и измеренному выходу y.
     * @param setpoint Текущая уставка температуры w(tau).
     * @param measurement Текущий выход объекта y(tau).
     * @return Структура PidStepOutput с управляющим сигналом и диагностикой.
     * @throws std::invalid_argument Если setpoint или measurement не являются конечными числами.
     */
    PidStepOutput compute(double setpoint, double measurement);

    /**
     * @brief Сбрасывает память регулятора (u_{tau-1}, e_{tau-1}, e_{tau-2}).
     */
    void reset();

    /** @brief Возвращает коэффициент q0 инкрементного представления. */
    double q0() const;

    /** @brief Возвращает коэффициент q1 инкрементного представления. */
    double q1() const;

    /** @brief Возвращает коэффициент q2 инкрементного представления. */
    double q2() const;

    /** @brief Возвращает текущую конфигурацию регулятора. */
    const PidGains& gains() const {
        return gains_;
    }

private:
    PidGains gains_;
    double uPrev_ = 0.0;
    double ePrev1_ = 0.0;
    double ePrev2_ = 0.0;
};
