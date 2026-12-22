#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Metrics.h"
#include "PidRegulator.h"
#include "PlantFactory.h"

namespace tmau::control {

/**
 * @file Simulation.h
 * @brief Замкнутая система «объект + ПИД-регулятор» и два режима симуляции.
 */

/**
 * @brief Полная конфигурация одного прогона.
 */
struct SimulationConfig {
    PlantKind plant = PlantKind::LinearSecondOrder;  ///< Объект управления.
    SimulationMode mode = SimulationMode::FixedSteps;///< Режим А или Б.
    PidConfig controller{};                          ///< Настройки регулятора.
    double setpoint = 1.0;                           ///< Задание w.
    int steps = 150;                                 ///< Число шагов для режима А.
    double epsilon = 0.01;                           ///< Порог |e| для режима Б.
    int settleHold = 5;                              ///< Сколько шагов подряд нужно |e| <= epsilon.
    int maxSteps = 3000;                             ///< Предохранительный лимит для режима Б.
};

/**
 * @brief Результат одного прогона.
 */
struct SimulationResult {
    std::vector<Sample> samples;      ///< Журнал шагов.
    QualityMetrics metrics;           ///< Показатели качества.
    bool stoppedByTolerance = false;  ///< Остановился ли режим Б по epsilon.
    std::string terminationReason;    ///< fixed_steps / tolerance_reached / max_steps_reached.
    double duration = 0.0;            ///< Длительность моделирования, с.
};

/**
 * @brief Симулятор замкнутой системы.
 *
 * Владеет объектом управления, сбрасывает его перед каждым запуском и
 * создаёт новый экземпляр PidRegulator, поэтому run() можно вызывать
 * повторно без остаточного состояния.
 */
class ClosedLoopSimulator {
public:
    /**
     * @brief Создать симулятор.
     * @param plant Объект управления (не может быть nullptr).
     * @param config Конфигурация прогона.
     * @throws std::invalid_argument Для некорректной конфигурации.
     */
    ClosedLoopSimulator(std::unique_ptr<IPlant> plant, const SimulationConfig& config);

    /**
     * @brief Выполнить моделирование.
     * @return Журнал, метрики и причина остановки.
     */
    SimulationResult run();

private:
    std::unique_ptr<IPlant> plant_;
    SimulationConfig config_;
};

}  // namespace tmau::control
