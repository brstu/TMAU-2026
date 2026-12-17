#pragma once

#include <cstddef>
#include <vector>

namespace tmau::control {

/**
 * @file Metrics.h
 * @brief Показатели качества переходного процесса.
 */

/**
 * @brief Одна строка журнала симуляции.
 */
struct Sample {
    long long index = 0;      ///< Номер шага, начиная с 1.
    double time = 0.0;        ///< Время окончания шага, с.
    double setpoint = 0.0;    ///< Задание w[k].
    double output = 0.0;      ///< Выход объекта y[k] после шага.
    double control = 0.0;     ///< Управляющее воздействие u[k].
    double error = 0.0;       ///< Ошибка e[k] = w[k] - y[k].
    bool saturated = false;   ///< Признак насыщения регулятора на шаге.
};

/**
 * @brief Численные показатели качества.
 */
struct QualityMetrics {
    double overshootPercent = 0.0;   ///< Перерегулирование, %.
    double settlingTime = 0.0;       ///< Время установления в 2 %-й зоне, с.
    bool settled = false;            ///< Достигнута ли 2 %-я зона к концу окна.
    double steadyStateError = 0.0;   ///< Средняя ошибка в последних 10 % шагов.
    double iae = 0.0;                ///< Интеграл абсолютной ошибки.
    double ise = 0.0;                ///< Интеграл квадрата ошибки.
    double maxAbsControl = 0.0;      ///< Максимум |u|.
    std::size_t saturatedSteps = 0;  ///< Число шагов с насыщением.
    double finalOutput = 0.0;        ///< Последнее значение y.
};

/**
 * @brief Рассчитать показатели качества по журналу симуляции.
 * @param samples Журнал шагов.
 * @param sampleTime Шаг квантования T0, с.
 * @param setpoint Задание, относительно которого считаются метрики.
 * @param bandFraction Полуширина зоны установления как доля |w| (по умолчанию 0.02).
 * @return Структура с метриками; для пустого журнала возвращаются нули.
 */
QualityMetrics evaluateMetrics(const std::vector<Sample>& samples,
                               double sampleTime,
                               double setpoint,
                               double bandFraction = 0.02);

}  // namespace tmau::control
