/**
 * @file PidRegulator.h
 * @brief Объявление структур параметров и класса дискретного ПИД-регулятора.
 */

#pragma once

/**
 * @struct PidGains
 * @brief Коэффициенты пропорционального, интегрального и дифференциального каналов.
 */
struct PidGains
{
    double kp = 0.0; ///< Пропорциональный коэффициент.
    double ki = 0.0; ///< Интегральный коэффициент.
    double kd = 0.0; ///< Дифференциальный коэффициент.
};

/**
 * @struct ControlLimits
 * @brief Границы управляющего сигнала исполнительного устройства.
 */
struct ControlLimits
{
    double min = -100.0; ///< Нижняя граница управляющего сигнала.
    double max = 100.0; ///< Верхняя граница управляющего сигнала.
};

/**
 * @class PidRegulator
 * @brief Дискретный ПИД-регулятор в инкрементной форме с ограничением выхода (anti-windup).
 *
 * Закон управления: u[k] = u[k-1] + du[k],
 * du[k] = Kp*(e[k]-e[k-1]) + Ki*e[k]*dt + (Kd/dt)*(e[k]-2*e[k-1]+e[k-2]).
 */
class PidRegulator
{
public:
    /**
     * @brief Конструирует регулятор с заданными коэффициентами и ограничениями.
     * @param gainsVal Коэффициенты Kp, Ki, Kd.
     * @param sampleTimeVal Шаг квантования dt.
     * @param limitsVal Ограничения управляющего сигнала.
     */
    PidRegulator(const PidGains& gainsVal, double sampleTimeVal, const ControlLimits& limitsVal);

    /**
     * @brief Вычисляет управляющее воздействие на текущем шаге.
     * @param setpoint Заданное значение регулируемой величины.
     * @param output Текущее значение выхода объекта.
     * @return Управляющее воздействие с учётом ограничений актуатора.
     */
    double compute(double setpoint, double output);

    /**
     * @brief Сбрасывает накопленное управление и историю ошибок.
     */
    void reset();

    /**
     * @brief Возвращает последнее вычисленное управление.
     * @return Значение u на текущем шаге.
     */
    double getLastControl() const;

    /**
     * @brief Возвращает коэффициенты регулятора.
     * @return Структура с коэффициентами Kp, Ki, Kd.
     */
    PidGains getGains() const;

    /**
     * @brief Возвращает шаг квантования регулятора.
     * @return Шаг квантования dt.
     */
    double getSampleTime() const;

private:
    // Ограничение значения пределами актуатора
    double clamp(double value) const;

    PidGains gains; ///< Коэффициенты каналов регулятора.
    double sampleTime; ///< Шаг квантования dt.
    ControlLimits limits; ///< Границы управляющего сигнала.
    double control = 0.0; ///< Накопленное управление u[k-1].
    double errorPrev = 0.0; ///< Ошибка предыдущего шага e[k-1].
    double errorPrev2 = 0.0; ///< Ошибка предпредыдущего шага e[k-2].
};