#pragma once

#include "Model.h"
#include "PidController.h"

#include <vector>

/// Режим остановки моделирования.
enum class StopMode {
    FixedSteps,  ///< Ровно maxSteps шагов (режим А).
    Tolerance    ///< До достижения |e| <= epsilon (режим Б).
};

/// Настройки одного эксперимента.
struct SimulationConfig {
    int maxSteps = 200;
    double dt = 0.5;
    double setpoint = 1.0;
    double epsilon = 1e-3;
    StopMode mode = StopMode::FixedSteps;
};

/// Одна строка протокола регулирования.
struct SimulationRow {
    int step = 0;
    double time = 0.0;
    double target = 0.0;
    double output = 0.0;
    double error = 0.0;
    double command = 0.0;
};

/// Показатели качества переходного процесса.
struct SimulationSummary {
    bool settled = false;
    int steps = 0;
    double overshootPercent = 0.0;
    int settlingStep = -1;
    double iae = 0.0;
    double ise = 0.0;
    double finalError = 0.0;
    double maxOutput = 0.0;
};

/**
 * @brief Замкнутый контур «объект + ПИД-регулятор».
 */
class Simulation {
public:
    /**
     * @brief Выполняет эксперимент и возвращает протокол регулирования.
     * @param model объект управления из ЛР №1
     * @param pid настроенный регулятор
     * @param config режим, уставка, шаг и ограничения
     * @param summary необязательный указатель на показатели качества
     */
    static std::vector<SimulationRow> run(const Model& model,
                                          PidController& pid,
                                          const SimulationConfig& config,
                                          SimulationSummary* summary = nullptr);
};
