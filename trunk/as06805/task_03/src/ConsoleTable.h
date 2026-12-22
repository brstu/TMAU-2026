#pragma once

#include <cstddef>
#include <iosfwd>

#include "Simulation.h"

namespace tmau::control {

/**
 * @file ConsoleTable.h
 * @brief Строгий табличный вывод результатов в консоль.
 */

/**
 * @brief Вывести журнал симуляции в виде таблицы.
 * @param out Поток вывода.
 * @param result Результат прогона.
 * @param maxRows Максимальное число строк; 0 — вывести все строки.
 */
void printSimulationTable(std::ostream& out,
                          const SimulationResult& result,
                          std::size_t maxRows = 0);

/**
 * @brief Вывести показатели качества.
 * @param out Поток вывода.
 * @param metrics Метрики.
 */
void printMetrics(std::ostream& out, const QualityMetrics& metrics);

}  // namespace tmau::control
