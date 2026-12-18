#pragma once

#include "Simulation.h"

#include <string>
#include <vector>

/**
 * @brief Запись протокола регулирования в CSV.
 */
class CsvLogger {
public:
    /**
     * @brief Сохраняет строки эксперимента в файл.
     * @param path путь к CSV-файлу
     * @param rows протокол регулирования
     * @return true, если файл успешно записан
     */
    static bool write(const std::string& path, const std::vector<SimulationRow>& rows);
};
