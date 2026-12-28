#pragma once

#include <string>
#include <vector>

#include "Simulator.h"

/**
 * @brief Экспорт результатов моделирования в CSV-файл.
 *
 * Формат: разделитель ";", первая строка - заголовок "tau;u;y".
 */
class CsvWriter {
public:
    /// Записать таблицу в файл. Возвращает false, если файл открыть не удалось.
    static bool write(const std::string& path, const std::vector<Sample>& samples);

    /// Сериализовать таблицу в строку (удобно для тестов).
    static std::string toCsv(const std::vector<Sample>& samples);
};
