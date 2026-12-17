#ifndef SIMULATOR_H
#define SIMULATOR_H

/**
 * @file simulator.h
 * @brief Объявление класса симуляции замкнутой системы автоматического управления.
 */

#include <vector>
#include <string>
#include "models.h"
#include "pid_regulator.h"

/**
 * @enum SimulationMode
 * @brief Режимы работы симуляции.
 */
enum class SimulationMode {
    FixedSteps,      ///< Режим А: фиксированное число шагов
    SteadyTolerance  ///< Режим Б: до достижения заданной точности
};

/**
 * @struct SimulationConfig
 * @brief Конфигурация параметров симуляции.
 */
struct SimulationConfig {
    SimulationMode mode;
    int maxSteps;
    double dt;
    double setpoint;
    double initialOutput;
    double tolerance;
    int steadyHoldSteps;
};

/**
 * @struct LoopRecord
 * @brief Структура записи данных одного шага симуляции для экспорта.
 */
struct LoopRecord {
    int step;
    double time;
    double setpoint;
    double output;
    double error;
    double control;
};

/**
 * @class Simulator
 * @brief Класс для проведения симуляции замкнутой системы и экспорта данных.
 */
class Simulator {
public:
    /**
     * @brief Конструктор симулятора.
     * @param plant Ссылка на объект управления.
     * @param regulator Ссылка на ПИД-регулятор.
     */
    Simulator(IPlant& plant, PidRegulator& regulator);

    /**
     * @brief Запуск симуляции по заданной конфигурации.
     * @param config Параметры симуляции (режим, шаги, уставка и т.д.).
     * @return Вектор записей результатов моделирования.
     */
    std::vector<LoopRecord> run(const SimulationConfig& config);

    /**
     * @brief Экспорт результатов в CSV-файл.
     * @param filePath Путь к выходному файлу.
     * @param records Вектор записей результатов моделирования.
     * @return true, если файл успешно открыт и записан; иначе false.
     */
    bool exportToCsv(const std::string& filePath, const std::vector<LoopRecord>& records) const;

    /**
     * @brief Признак достижения установившегося режима в последнем запуске (Режим Б).
     * @return true, если ошибка удерживалась в заданном коридоре требуемое число тактов.
     */
    bool steadyStateReached() const { return steadyStateReached_; }

private:
    IPlant& plant_;
    PidRegulator& regulator_;
    bool steadyStateReached_ = false; ///< Флаг достижения установившегося режима.
};

#endif // SIMULATOR_H