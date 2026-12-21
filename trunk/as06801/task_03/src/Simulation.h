#pragma once
/**
 * @file Simulation.h
 * @brief Замкнутый контур «ПИД-регулятор + объект управления», режимы А и Б,
 *        табличный вывод и экспорт в CSV.
 */

#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

#include "Model.h"
#include "PidController.h"

namespace tmau::as06801 {

/// @brief Режим проведения симуляции.
enum class SimulationMode {
    FixedSteps,    ///< Режим А: ровно n шагов.
    UntilError     ///< Режим Б: останов при |e_tau| <= epsilon.
};

/// @brief Причина остановки расчёта.
enum class StopReason {
    Completed,        ///< Выполнены все n шагов режима А.
    ToleranceReached, ///< Достигнут допуск |e| <= epsilon (режим Б).
    MaxStepsReached,  ///< В режиме Б исчерпан лимит maxSteps.
    Diverged          ///< Получено неконечное значение выхода.
};

/// @brief Одна строка результатов моделирования.
struct Sample {
    std::size_t step = 0;       ///< Номер такта tau.
    double time = 0.0;          ///< Время tau * dt.
    double setpoint = 0.0;      ///< Заданное значение w.
    double output = 0.0;        ///< Выход объекта y.
    double error = 0.0;         ///< Ошибка e = w - y.
    double control = 0.0;       ///< Управляющее воздействие u, поданное на объект.
};

/// @brief Параметры запуска симуляции.
struct SimulationConfig {
    SimulationMode mode = SimulationMode::FixedSteps; ///< Режим А или Б.
    std::size_t steps = 100;   ///< Число шагов в режиме А.
    double tolerance = 0.5;    ///< Допустимая ошибка epsilon в режиме Б.
    std::size_t maxSteps = 5000; ///< Ограничение шагов в режиме Б.
    double initialOutput = 0.0;  ///< Начальное значение выхода y_0.
    double setpoint = 25.0;      ///< Постоянное задание w.
    double dt = 0.1;             ///< Шаг квантования.
};

/// @brief Результат моделирования.
struct SimulationResult {
    std::vector<Sample> samples;           ///< Отсчёты tau = 0 ... N.
    StopReason reason = StopReason::Completed; ///< Причина остановки.
    bool reachedTolerance = false;         ///< Достигнут ли допуск в режиме Б.
};

/**
 * @brief Выполняет замкнутое моделирование объекта с ПИД-регулятором.
 *
 * На каждом шаге: e = w - y; u = controller.update(e);
 * y_{tau+1} = model.nextStep(y, y_previous, u, dt).
 * В режиме А выполняется ровно config.steps шагов (в результате steps + 1 отсчёт).
 * В режиме Б расчёт останавливается на первом отсчёте с |e| <= tolerance,
 * но не позднее config.maxSteps шагов.
 * @throws std::invalid_argument При некорректных параметрах конфигурации.
 */
SimulationResult simulate(const Model& model, PidController& controller,
                          const SimulationConfig& config);

/// @brief Строковое описание режима для вывода.
std::string modeLabel(SimulationMode mode);

/// @brief Строковое описание причины остановки.
std::string stopReasonLabel(StopReason reason);

/// @brief Печатает результаты в виде строгой таблицы в поток out.
void printTable(const std::vector<Sample>& samples, std::ostream& out);

/// @brief Сохраняет результаты в CSV-файл (столбцы step,time,setpoint,output,error,control).
/// @return true при успешной записи.
bool saveCsv(const std::vector<Sample>& samples, const std::string& path);

}  // namespace tmau::as06801
