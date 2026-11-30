/**
 * @file loop_simulator.hpp
 * @brief Объявление структур данных и класса симуляции замкнутой системы автоматического управления.
 */

#pragma once

#include "pid_regulator.hpp"
#include "plant_models.hpp"

#include <string>
#include <vector>

namespace lab03 {

/**
 * @enum SimulationMode
 * @brief Режимы завершения симуляции замкнутой САУ.
 */
enum class SimulationMode {
    FixedSteps = 1,      ///< Режим А: моделирование в течение фиксированного числа шагов n.
    SteadyTolerance = 2  ///< Режим Б: моделирование до выполнения условия |e(tau)| <= epsilon.
};

/**
 * @struct LoopRecord
 * @brief Запись состояния контура управления на одном дискретном шаге tau.
 */
struct LoopRecord {
    int step{0};          ///< Порядковый номер такта tau.
    double time{0.0};     ///< Момент модельного времени t = tau * delta_t.
    double setpoint{0.0}; ///< Заданное значение (уставка) w(tau).
    double output{0.0};   ///< Регулируемая переменная (температура) y(tau).
    double error{0.0};    ///< Ошибка регулирования e(tau) = w(tau) - y(tau).
    double control{0.0};  ///< Сформированное управляющее воздействие u(tau).
};

/**
 * @struct SimulationConfig
 * @brief Конфигурация параметров запуска симуляции замкнутого контура.
 */
struct SimulationConfig {
    SimulationMode mode{SimulationMode::FixedSteps}; ///< Выбранный режим симуляции (А или Б).
    double setpoint{50.0};                           ///< Целевое значение уставки w.
    double initialOutput{20.0};                      ///< Начальное состояние объекта y0.
    double timeStep{0.5};                            ///< Шаг дискретизации delta_t (> 0).
    int maxSteps{100};                               ///< Число шагов n (для Режима А) или защитный предел шагов (для Режима Б).
    double tolerance{0.05};                          ///< Допустимая абсолютная ошибка epsilon (для Режима Б).
    int steadyHoldSteps{3};                          ///< Число подряд идущих тактов удержания внутри зоны |e| <= epsilon.
};

/**
 * @class ClosedLoopSimulator
 * @brief Координатор замкнутого контура управления «ПИД-регулятор + Объект».
 */
class ClosedLoopSimulator {
public:
    /**
     * @brief Конструирует симулятор для заданного объекта управления и ПИД-регулятора.
     * @param plant Ссылка на полиморфный объект управления.
     * @param regulator Ссылка на экземпляр дискретного ПИД-регулятора.
     */
    ClosedLoopSimulator(IControlledPlant& plant, IncrementalPid& regulator) noexcept;

    /**
     * @brief Выполняет цикл моделирования в соответствии с переданной конфигурацией.
     * @param config Параметры режима А или Б.
     * @return Вектор записей траектории по всем тактам.
     * @throws PlantDomainError При некорректных параметрах конфигурации.
     */
    std::vector<LoopRecord> run(const SimulationConfig& config);

    /**
     * @brief Сохраняет результаты траектории в CSV-файл с заголовком tau,t,w,y,e,u.
     * @param filePath Путь к выходному файлу.
     * @param records Массив точек траектории.
     * @throws PlantDomainError При ошибке открытия или записи файла.
     */
    static void exportToCsv(const std::string& filePath, const std::vector<LoopRecord>& records);

private:
    IControlledPlant& plant_;
    IncrementalPid& regulator_;
};

} // namespace lab03
