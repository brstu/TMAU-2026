#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include "Metrics.h"
#include "Simulation.h"

namespace tmau::control {

/**
 * @file CsvExporter.h
 * @brief Экспорт журналов симуляции и сводных метрик в CSV.
 */

/**
 * @brief Ошибка записи CSV-файла.
 */
class CsvError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @brief Сводная запись об одном сценарии.
 *
 * Используется демонстрационным режимом для формирования единого
 * summary.csv, по которому строятся таблицы и графики отчёта.
 */
struct SummaryRecord {
    std::string scenario;              ///< Имя сценария.
    std::string plant;                 ///< Объект (linear/friction/ode).
    std::string mode;                  ///< Режим A/B.
    std::string law;                   ///< Закон P/PI/PID.
    double setpoint = 0.0;             ///< Задание w.
    PidGains gains{};                  ///< Коэффициенты регулятора.
    int sampleCount = 0;               ///< Фактическое число шагов.
    double duration = 0.0;             ///< Длительность, с.
    QualityMetrics metrics{};          ///< Показатели качества.
    bool stoppedByTolerance = false;   ///< Признак остановки по epsilon.
    std::string termination;           ///< Причина остановки.
    std::string file;                  ///< Имя CSV-файла с журналом.
};

/**
 * @brief Записать журнал симуляции в CSV.
 * @param path Путь к файлу; родительские каталоги создаются автоматически.
 * @param result Результат прогона.
 * @throws CsvError Если файл не удалось открыть.
 */
void writeSimulationCsv(const std::filesystem::path& path,
                        const SimulationResult& result);

/**
 * @brief Записать сводную таблицу сценариев.
 * @param path Путь к summary.csv.
 * @param records Записи сценариев.
 * @throws CsvError Если файл не удалось открыть.
 */
void writeSummaryCsv(const std::filesystem::path& path,
                     const std::vector<SummaryRecord>& records);

/**
 * @brief Отформатировать число для CSV (фиксированная точность).
 * @param value Значение.
 * @param precision Число знаков после запятой.
 * @return Строка с десятичной точкой.
 */
std::string formatCsvNumber(double value, int precision = 6);

}  // namespace tmau::control
