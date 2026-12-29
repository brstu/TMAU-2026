/**
 * @file control_loop.hpp
 * @brief Объявление структур данных и класса симуляции замкнутого контура управления (Вариант 17).
 */

#pragma once

#include "recurrent_pid.hpp"
#include "thermal_objects.hpp"

#include <string>
#include <vector>

namespace var17_pid {

/**
 * @enum RunStopMode
 * @brief Критерий остановки процесса моделирования замкнутой САУ.
 */
enum class RunStopMode {
    FixedStepCount = 1,   ///< Режим А: расчёт строго в течение заданного количества шагов n.
    ErrorBandSettled = 2  ///< Режим Б: остановка при входе и удержании ошибки в зоне |e(tau)| <= epsilon.
};

/**
 * @struct StepSnapshot
 * @brief Состояние замкнутой системы на одном дискретном такте tau.
 */
struct StepSnapshot {
    int tau{0};          ///< Номер дискретного такта.
    double timeSec{0.0}; ///< Момент модельного времени t = tau * delta_t.
    double target{0.0};  ///< Заданное значение (уставка) w(tau).
    double output{0.0};  ///< Выходная величина объекта y(tau).
    double error{0.0};   ///< Ошибка рассогласования e(tau) = w(tau) - y(tau).
    double control{0.0}; ///< Управляющий сигнал регулятора u(tau).
};

/**
 * @struct LoopSettings
 * @brief Настройки запуска моделирования контура управления.
 */
struct LoopSettings {
    RunStopMode mode{RunStopMode::FixedStepCount}; ///< Выбранный режим остановки (А или Б).
    double targetValue{50.0};                      ///< Заданная температура / уставка w.
    double initialOutput{20.0};                    ///< Начальное состояние объекта y0.
    double deltaT{0.5};                            ///< Шаг дискретизации времени (> 0).
    int stepLimit{100};                            ///< Число шагов n (Режим А) или защитный лимит (Режим Б).
    double epsilon{0.05};                          ///< Допустимая абсолютная ошибка установившегося режима.
    int holdTicks{3};                              ///< Число подряд идущих тактов удержания в допуске epsilon.
};

/**
 * @class ControlLoopRunner
 * @brief Класс выполнения моделирования замкнутого контура «Регулятор + Объект управления».
 */
class ControlLoopRunner {
public:
    /**
     * @brief Конструирует координатор замкнутого контура.
     * @param object Ссылка на объект управления.
     * @param controller Ссылка на дискретный ПИД-регулятор.
     */
    ControlLoopRunner(ThermalObjectBase& object, RecurrentPidController& controller) noexcept;

    /**
     * @brief Запускает процесс моделирования по заданным параметрам.
     * @param settings Конфигурация режима А или Б.
     * @return Вектор снимков состояния контура на каждом такте.
     * @throws ObjectStateError При некорректных параметрах запуска.
     */
    std::vector<StepSnapshot> simulate(const LoopSettings& settings);

    /**
     * @brief Сохраняет таблицу переходного процесса в CSV-файл (tau,t,w,y,e,u).
     * @param fileName Путь к создаваемому CSV-файлу.
     * @param snapshots Массив результатов симуляции.
     * @throws ObjectStateError При невозможности записи файла.
     */
    static void writeCsv(const std::string& fileName, const std::vector<StepSnapshot>& snapshots);

private:
    ThermalObjectBase& object_;
    RecurrentPidController& controller_;
};

} // namespace var17_pid
