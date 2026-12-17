/**
 * @file TerminalMenu.hpp
 * @brief Консольный интерфейс и разбор аргументов командной строки.
 */

#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace tmau::as06811 {

/**
 * @struct CliOptions
 * @brief Параметры запуска консольного приложения.
 */
struct CliOptions {
    bool headlessBatch = false;
    std::string exportCsvPath;
};

/**
 * @class TerminalMenu
 * @brief Интерактивный и пакетный контроллер запуска экспериментов САУ.
 */
class TerminalMenu {
public:
    /**
     * @brief Разбирает аргументы командной строки.
     * @param args Список аргументов (без имени исполняемого файла).
     * @return Заполненная структура CliOptions.
     * @throws std::invalid_argument при неизвестном флаге или отсутствии значения после --export-csv.
     */
    static CliOptions parseArgs(const std::vector<std::string>& args);

    /**
     * @brief Запускает либо пакетную демонстрацию (--batch), либо интерактивный диалог.
     * @param in Входной поток.
     * @param out Выходной поток.
     * @param err Поток диагностики ошибок.
     * @param opts Параметры запуска.
     * @return Код возврата процесса (0 при успехе, 1 при ошибке входных данных или расхождении).
     */
    static int runSession(
        std::istream& in,
        std::ostream& out,
        std::ostream& err,
        const CliOptions& opts
    );
};

} // namespace tmau::as06811
