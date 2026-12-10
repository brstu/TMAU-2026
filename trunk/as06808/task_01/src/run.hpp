#pragma once

#include <vector>

#include "models.hpp"
#include "signals.hpp"

/// Одна строка таблицы результатов.
struct Point {
    int step;        ///< Номер шага tau.
    double input;    ///< Входное воздействие u(tau).
    double output;   ///< Выход объекта y(tau).
};

/**
 * @brief Прогнать модель под выбранным сигналом.
 * @param model Модель (будет сброшена в y0).
 * @param signal Тип воздействия.
 * @param steps Количество шагов n.
 * @param y0 Начальное значение выхода.
 */
std::vector<Point> simulate(Model& model, Signal signal, int steps, double y0);
