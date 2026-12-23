/**
 * @file CliOptions.h
 * @brief Разбор аргументов командной строки.
 */
#ifndef CLI_OPTIONS_H
#define CLI_OPTIONS_H

#include <string>
#include <vector>

#include "PidController.h"
#include "PlantFactory.h"
#include "Simulation.h"

/// @brief Все настройки запуска программы.
struct CliOptions {
    PlantType plant = PlantType::DiffEquation; ///< Выбранный объект.
    SimConfig sim;                             ///< Режим и параметры симуляции.
    PidParams pid;                             ///< Коэффициенты регулятора.
    bool pidGiven = false;                     ///< Коэффициенты заданы вручную.
    std::string csvPath;                       ///< Файл CSV (пусто — не сохранять).
    bool quiet = false;                        ///< Не печатать таблицу в консоль.
    bool plot = true;                          ///< Показать график сразу после запуска.
    bool help = false;                         ///< Запрошена справка.
};

/**
 * @brief Разобрать аргументы вида `--plant 1 --mode B --eps 0.05 ...`.
 *
 * Поддерживаются: `--plant 1|2|3`, `--mode A|B`, `--setpoint`, `--steps`,
 * `--eps`, `--hold`, `--max-steps`, `--kp`, `--ki`, `--kd`, `--umin`, `--umax`,
 * `--csv`, `--quiet`, `--plot`, `--no-plot`, `--help`.
 *
 * @param args  Аргументы без имени программы.
 * @param opts  [in,out] Заполняется разобранными значениями.
 * @param error [out] Текст ошибки при неудаче.
 * @return @c true при успехе.
 */
bool parseArguments(const std::vector<std::string>& args, CliOptions& opts, std::string& error);

/// @brief Текст справки по ключам.
std::string usageText();

#endif // CLI_OPTIONS_H
