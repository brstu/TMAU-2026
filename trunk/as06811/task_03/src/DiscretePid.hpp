/**
 * @file DiscretePid.hpp
 * @brief Дискретный ПИД-регулятор.
 */

#pragma once

#include <array>

namespace tmau::as06811 {

/**
 * @struct RegulatorConfig
 * @brief Параметры настройки дискретного ПИД-регулятора и границ исполнительного механизма.
 */
struct RegulatorConfig {
    /** @brief Пропорциональный коэффициент Kp. */
    double kp = 1.0;
    /** @brief Интегральный коэффициент Ki. */
    double ki = 0.0;
    /** @brief Дифференциальный коэффициент Kd. */
    double kd = 0.0;
    /** @brief Период квантования по времени dt (> 0). */
    double dt = 0.1;
    /** @brief Нижнее ограничение управляющего сигнала uMin. */
    double uMin = -250.0;
    /** @brief Верхнее ограничение управляющего сигнала uMax. */
    double uMax = 250.0;
    /** @brief Флаг включения защиты от интегрального насыщения (Anti-windup). */
    bool enableAntiWindup = true;
};

/**
 * @struct ControlTick
 * @brief Результат одного шага вычисления управляющего воздействия.
 */
struct ControlTick {
    /** @brief Ошибка регулирования e = w - y до подачи управления. */
    double err = 0.0;
    /** @brief Пропорциональная добавка delta_P. */
    double pDelta = 0.0;
    /** @brief Интегральная добавка delta_I. */
    double iDelta = 0.0;
    /** @brief Дифференциальная добавка delta_D. */
    double dDelta = 0.0;
    /** @brief Выходной сигнал регулятора после ограничения u(tau). */
    double signal = 0.0;
    /** @brief Истина, если расчётный сигнал вышел за пределы [uMin, uMax]. */
    bool clamped = false;
};

/**
 * @class DiscretePid
 * @brief Рекуррентный дискретный ПИД-регулятор на базе кольцевого буфера ошибок.
 */
class DiscretePid {
public:
    /**
     * @brief Создаёт регулятор и проверяет допустимость настроек.
     * @param cfg Структура настроек ПИД-регулятора.
     * @throws std::invalid_argument при некорректных коэффициентах, dt <= 0 или uMin > uMax.
     */
    explicit DiscretePid(const RegulatorConfig& cfg);

    /**
     * @brief Создаёт регулятор через классические постоянные времени (K, T, Td).
     * @param k Общий коэффициент усиления K.
     * @param tInt Постоянная интегрирования T (<= 0 отключает I-звено).
     * @param tDiff Постоянная дифференцирования Td.
     * @param dt Шаг квантования (> 0).
     * @param uMin Нижний предел управления.
     * @param uMax Верхний предел управления.
     * @param enableAntiWindup Включение Anti-windup.
     * @return Настроенный экземпляр DiscretePid.
     */
    static DiscretePid fromTimeParams(
        double k,
        double tInt,
        double tDiff,
        double dt,
        double uMin = -250.0,
        double uMax = 250.0,
        bool enableAntiWindup = true
    );

    /**
     * @brief Вычисляет управляющий сигнал на текущем такте.
     * @param target Задающее воздействие (уставка) w(tau).
     * @param feedback Текущий измеренный выход объекта y(tau).
     * @return Структура ControlTick с приращениями и выходным сигналом.
     */
    ControlTick evaluate(double target, double feedback);

    /**
     * @brief Очищает историю ошибок и накопленный уровень управления.
     */
    void clearState();

    /** @brief Возвращает текущую конфигурацию регулятора. */
    const RegulatorConfig& settings() const noexcept { return cfg_; }

    /** @brief Коэффициент q0 разностной формы. */
    double coeffQ0() const;

    /** @brief Коэффициент q1 разностной формы. */
    double coeffQ1() const;

    /** @brief Коэффициент q2 разностной формы. */
    double coeffQ2() const;

private:
    RegulatorConfig cfg_;
    double lastControl_ = 0.0;
    std::array<double, 2> errHist_{0.0, 0.0};
};

} // namespace tmau::as06811
