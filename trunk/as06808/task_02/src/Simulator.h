#pragma once

#include <cstddef>
#include <vector>

#include "IModel.h"
#include "SignalGenerator.h"

/// Одна строка таблицы результатов моделирования.
struct Sample {
    std::size_t tau;  ///< Номер шага дискретного времени.
    double u;         ///< Входное воздействие.
    double y;         ///< Выход объекта.
};

/**
 * @brief Движок моделирования: прогоняет модель под выбранным сигналом.
 */
class Simulator {
public:
    Simulator(const IModel& model, SignalType signal, double y0);

    /**
     * @brief Выполнить заданное количество шагов.
     * @param steps Количество шагов n.
     * @return Таблица отчётов по шагам (длина равна steps).
     */
    std::vector<Sample> run(std::size_t steps) const;

private:
    const IModel& model_;
    SignalType signal_;
    double y0_;
};
