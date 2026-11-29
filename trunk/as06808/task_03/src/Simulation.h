#pragma once

#include <cstddef>
#include <vector>

#include "IPlant.h"
#include "PidController.h"

/// Одна строка протокола регулирования.
struct ControlSample {
    std::size_t tau;   ///< Номер шага.
    double setpoint;   ///< Заданное значение.
    double y;          ///< Выход объекта.
    double u;          ///< Управляющее воздействие.
    double error;      ///< Ошибка регулирования e = setpoint - y.
};

/// Настройки сеанса моделирования.
struct SimulationConfig {
    double setpoint = 1.0;      ///< Заданное значение.
    double initialOutput = 0.0; ///< Начальное состояние объекта.
    std::size_t maxSteps = 100; ///< Максимальное число шагов (режим А: ровно столько).

    /// Режим Б: остановиться, когда |e| <= epsilon.
    bool stopWhenSettled = false;
    double epsilon = 1e-3;      ///< Порог установившегося режима.
};

/// Результат сеанса моделирования.
struct SimulationResult {
    std::vector<ControlSample> samples; ///< Протокол по шагам.
    bool settled = false;               ///< Достигнут ли установившийся режим.
    double overshoot = 0.0;             ///< Максимальное превышение, %.
    double finalError = 0.0;            ///< Ошибка на последнем шаге.
};

/**
 * @brief Движок замкнутой системы "ПИД-регулятор + объект".
 *
 * Поддерживает два режима из задания:
 *  - режим А — фиксированное число шагов n;
 *  - режим Б — моделирование до |e| <= epsilon.
 */
class Simulation {
public:
    /**
     * @brief Прогнать замкнутую систему.
     * @param plant Объект управления (сбрасывается в initialOutput).
     * @param pid Регулятор (сбрасывается перед запуском).
     * @param config Настройки сеанса.
     */
    static SimulationResult run(IPlant& plant, PidController& pid, const SimulationConfig& config);
};
