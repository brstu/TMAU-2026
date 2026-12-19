/**
 * @file Simulation.h
 * @brief Параметры, табличные отсчёты и интерфейс замкнутого моделирования.
 */

#ifndef SIMULATION_H
#define SIMULATION_H

#include "Model.h"
#include "SetpointSchedule.h"
#include "PIDController.h"

#include <string>
#include <vector>

/** @brief Режим выполнения моделирования. */
enum class SimulationMode {
    FixedSteps = 1,      ///< Режим А: заранее заданное число шагов.
    UntilTolerance = 2   ///< Режим Б: выполнение до устойчивого попадания в допуск.
};

/** @brief Результаты одного шага моделирования. */
struct SimulationPoint {
    int tau; ///< Номер дискретного отсчёта; начальное состояние имеет номер 0.
    double setpoint; ///< Заданное значение выхода.
    double output; ///< Фактическое состояние объекта.
    double error; ///< Разность между уставкой и текущим выходом.
    double control; ///< Управление, использованное для перехода к этому состоянию.
};

/** @brief Параметры запуска ПИД-моделирования. */
struct SimulationConfig {
    SimulationMode mode = SimulationMode::FixedSteps;
    int steps = 100;
    double tolerance = 0.01;
    int maxSteps = 10000; ///< Защитное ограничение числа шагов для режима Б.
    int stableSteps = 5; ///< Необходимое число последовательных попаданий в допуск.
    double initialValue = 0.0;
    double setpoint = 1.0;
    double deltaT = 0.1;
};

/**
 * @brief Выполняет замкнутое моделирование объекта с ПИД-регулятором.
 * @param model Выбранная математическая модель.
 * @param controller Регулятор, внутреннее состояние которого сбрасывается перед запуском.
 * @param config Начальные условия и параметры остановки.
 * @return Последовательность отсчётов, начиная с нулевого состояния.
 * @throws std::invalid_argument Если параметры симуляции недопустимы.
 */
std::vector<SimulationPoint> runPIDSimulation(
    const Model& model, PIDController& controller, const SimulationConfig& config);

/** @brief Моделирует смену уставок без сброса состояния между ступенями.
 * Расписание заменяет config.setpoint. В режиме Б допуск проверяется
 * с последней смены уставки. Начальный отсчёт в серию не включается.
 */
std::vector<SimulationPoint> runPIDSimulation(
    const Model& model, PIDController& controller, const SimulationConfig& config,
    const SetpointSchedule& schedule);

/**
 * @brief Сохраняет результаты моделирования в CSV-файл.
 * @param points Набор вычисленных отсчётов.
 * @param modelName Название использованного объекта управления.
 * @param fileName Путь к выходному CSV-файлу.
 * @return true при успешном завершении записи.
 * @details Используется UTF-8 BOM и десятичная точка для согласованного чтения
 * таблицы Python-скриптом построения переходных процессов.
 */
bool savePIDCsv(const std::vector<SimulationPoint>& points,
                const std::string& modelName, const std::string& fileName);

#endif
