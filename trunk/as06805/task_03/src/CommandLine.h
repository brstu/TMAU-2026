#pragma once

#include <filesystem>
#include <iosfwd>
#include <stdexcept>
#include <string>

#include "Simulation.h"

namespace tmau::control {

/**
 * @file CommandLine.h
 * @brief Разбор аргументов командной строки и интерактивный мастер.
 */

/**
 * @brief Ошибка разбора аргументов или ввода пользователя.
 */
class CliError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @brief Результат разбора командной строки.
 */
struct CliOptions {
    bool showHelp = false;        ///< Показать справку.
    bool listPlants = false;      ///< Показать список объектов.
    bool demo = false;            ///< Запустить демонстрационные сценарии.
    bool interactive = false;     ///< Запустить интерактивный мастер.
    bool printTable = true;       ///< Печатать таблицу шагов.
    bool quiet = false;           ///< Не печатать таблицу и метрики.
    std::filesystem::path demoDirectory = "results";  ///< Каталог демо-CSV.
    std::filesystem::path csvPath;                    ///< Путь для CSV одного прогона.
    SimulationConfig simulation;                      ///< Конфигурация прогона.
};

/**
 * @brief Разобрать аргументы main().
 * @param argc Количество аргументов.
 * @param argv Массив аргументов.
 * @return Заполненные опции.
 * @throws CliError При неизвестной опции или некорректном значении.
 */
CliOptions parseCommandLine(int argc, char** argv);

/**
 * @brief Напечатать справку по программе.
 * @param out Поток вывода.
 */
void printHelp(std::ostream& out);

/**
 * @brief Напечатать таблицу доступных объектов и их параметры.
 * @param out Поток вывода.
 */
void printPlantList(std::ostream& out);

/**
 * @brief Интерактивный мастер настройки прогона.
 * @param in Поток ввода.
 * @param out Поток вывода.
 * @return Конфигурация, введённая пользователем.
 * @throws CliError При завершении ввода или ошибке чтения.
 */
SimulationConfig promptSimulation(std::istream& in, std::ostream& out);

}  // namespace tmau::control
