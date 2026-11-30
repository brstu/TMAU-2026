#pragma once

#include <string>
#include <vector>

#include "Simulation.h"

/**
 * @brief Сохранение протокола регулирования в CSV.
 *
 * Формат: разделитель ";", колонки tau;setpoint;y;u;error.
 */
class CsvLogger {
public:
    /// Сериализовать протокол в строку.
    static std::string toCsv(const std::vector<ControlSample>& samples);

    /// Записать протокол в файл (UTF-8 с BOM).
    static bool save(const std::string& path, const std::vector<ControlSample>& samples);
};
