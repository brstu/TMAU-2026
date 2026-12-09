/**
 * @file ClosedLoop.h
 * @brief Моделирование замкнутой САУ «ПИД-регулятор — объект» и показатели качества.
 */
#ifndef CLOSED_LOOP_H
#define CLOSED_LOOP_H

#include <vector>

#include "Model.h"
#include "PIDController.h"

/// Режим проведения симуляции
enum class SimMode {
    FixedSteps,  ///< Режим А: фиксированное число шагов n
    UntilSettled ///< Режим Б: до достижения \f$|e_\tau| \le \varepsilon\f$
};

/// Параметры симуляции
struct SimConfig {
    SimMode mode = SimMode::FixedSteps; ///< режим
    int steps = 100;       ///< Режим А: число шагов n
    double epsilon = 0.1;  ///< Режим Б: допустимая ошибка \f$\varepsilon\f$
    /// Режим Б: сколько тактов подряд ошибка должна быть в пределах
    /// \f$\varepsilon\f$ (1 — остановка при первом попадании)
    int holdSteps = 5;
    int maxSteps = 10000;  ///< Режим Б: защита от бесконечного цикла
};

/// Один такт замкнутой системы
struct LoopSample {
    int k = 0;      ///< номер такта
    double t = 0.0; ///< время \f$t = k \Delta t\f$
    double w = 0.0; ///< задание (уставка температуры)
    double y = 0.0; ///< выход объекта \f$y_k\f$
    double e = 0.0; ///< ошибка \f$e_k = w - y_k\f$
    double u = 0.0; ///< управление \f$u_k\f$
};

/// Результат симуляции
struct SimResult {
    std::vector<LoopSample> samples; ///< таблица тактов
    bool settled = false; ///< Режим Б: условие \f$|e| \le \varepsilon\f$ выполнено
    int settledAt = -1;   ///< Режим Б: такт, на котором симуляция остановлена
};

/**
 * @brief Моделирует замкнутую систему.
 *
 * На такте k: \f$e_k = w - y_k\f$, \f$u_k = \mathrm{PID}(e_k)\f$,
 * затем объект рассчитывает \f$y_{k+1}\f$. Объект и регулятор
 * предварительно сбрасываются.
 *
 * @param plant    объект управления (из ПР №1)
 * @param pid      регулятор
 * @param setpoint заданное значение \f$w\f$
 * @param config   режим и параметры симуляции
 * @return таблица тактов и признак достижения установившегося режима
 * @throw std::invalid_argument при некорректных параметрах режима
 */
SimResult simulateClosedLoop(Model& plant, PIDController& pid, double setpoint,
                             const SimConfig& config);

/**
 * @brief Реакция объекта без регулятора на постоянное воздействие.
 * @param plant объект управления
 * @param input постоянный вход \f$u\f$
 * @param steps число шагов
 * @param dt    шаг времени для столбца t
 * @return таблица тактов (w = 0, e = 0)
 */
std::vector<LoopSample> simulateOpenLoop(Model& plant, double input, int steps, double dt);

/// Показатели качества переходного процесса
struct QualityMetrics {
    double overshoot = 0.0;     ///< перерегулирование, %
    double riseTime = -1.0;     ///< время нарастания 10–90 %, -1 если не достигнуто
    double settlingTime = -1.0; ///< время установления (полоса ±band), -1 если нет
    double steadyError = 0.0;   ///< \f$|e|\f$ на последнем такте
    double iae = 0.0;           ///< \f$\sum |e_k| \Delta t\f$
    double maxControl = 0.0;    ///< наибольшее \f$|u|\f$
};

/**
 * @brief Рассчитывает показатели качества.
 * @param samples таблица тактов (уставка постоянна)
 * @param band    полуширина полосы установления в долях \f$|w|\f$ (по умолчанию 2 %)
 * @return показатели качества
 */
QualityMetrics computeMetrics(const std::vector<LoopSample>& samples, double band = 0.02);

#endif // CLOSED_LOOP_H
