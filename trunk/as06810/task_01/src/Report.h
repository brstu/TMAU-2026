#pragma once

#include "Simulation.h"

#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

namespace lab01 {

/** @brief Краткая информация об одном сохранённом опыте. */
struct RunSummary {
    std::string modelTag;   ///< Тег модели.
    std::string signalTag;  ///< Тег воздействия.
    std::string csvFile;    ///< Имя CSV-файла без каталога.
    double minOutput = 0.0; ///< Минимум выхода.
    double maxOutput = 0.0; ///< Максимум выхода.
    double finalOutput = 0.0; ///< Последнее значение выхода.
};

/**
 * @brief Напечатать траекторию в виде строгой ASCII-таблицы.
 * @param result Результат опыта.
 * @param output Поток вывода.
 */
void printTable(const RunResult& result, std::ostream& output);

/**
 * @brief Сохранить траекторию в CSV с полной точностью double.
 * @param path Путь к файлу.
 * @param result Результат опыта.
 * @throws std::runtime_error Если каталог или файл не удалось создать.
 */
void writeCsv(const std::filesystem::path& path, const RunResult& result);

/**
 * @brief Напечатать сводную таблицу по всем опытам.
 */
void printSummaryTable(const std::vector<RunSummary>& summaries, std::ostream& output);

/**
 * @brief Сохранить сводную таблицу в doc/summary.csv.
 */
void writeSummaryCsv(const std::filesystem::path& path,
                     const std::vector<RunSummary>& summaries);

/**
 * @brief Записать список CSV последнего запуска для plot_results.py.
 */
void writeLastRun(const std::filesystem::path& path,
                  const std::vector<RunSummary>& summaries);

} // namespace lab01
