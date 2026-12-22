#ifndef SIMULATION_H
#define SIMULATION_H

#include <vector>

#include "PIDController.h"
#include "Model.h"

/**
 * @brief Содержит результаты моделирования системы управления.
 *
 * Хранит временные ряды заданного значения, выхода модели,
 * ошибки и управляющего воздействия.
 */
struct SimulationResult {
    std::vector<double> time;           ///< Моменты времени.
    std::vector<double> setpoint;       ///< Заданные значения.
    std::vector<double> output;         ///< Выход замкнутой системы.
    std::vector<double> openLoopOutput; ///< Выход разомкнутой системы.
    std::vector<double> error;          ///< Ошибка регулирования.
    std::vector<double> control;        ///< Управляющее воздействие PID-регулятора.

    bool toleranceReached = false; ///< Признак достижения заданной точности.
};

/**
 * @brief Выполняет моделирование системы с PID-регулятором.
 *
 * Поддерживает запуск моделирования на фиксированное количество
 * шагов или до достижения заданной точности.
 */
class Simulation {
private:
    PIDController& controller; ///< PID-регулятор.
    Model& model;               ///< Модель замкнутой системы.
    Model& openLoopModel;       ///< Модель разомкнутой системы.
    double dt;                  ///< Шаг моделирования по времени.

public:
    /**
     * @brief Создаёт объект моделирования.
     * @param pid Ссылка на PID-регулятор.
     * @param plant Ссылка на модель замкнутой системы.
     * @param openLoopPlant Ссылка на модель разомкнутой системы.
     * @param timeStep Шаг моделирования по времени.
     */
    Simulation(
        PIDController& pid,
        Model& plant,
        Model& openLoopPlant,
        double timeStep
    );

    /**
     * @brief Выполняет моделирование заданное количество шагов.
     * @param setpoint Заданное значение выхода системы.
     * @param steps Количество шагов моделирования.
     * @param initialValue Начальное значение выхода модели.
     * @return Структура с результатами моделирования.
     */
    SimulationResult runFixed(
        double setpoint,
        int steps,
        double initialValue = 0.0
    );

    /**
     * @brief Выполняет моделирование до достижения заданной точности
     * или исчерпания максимального количества шагов.
     * @param setpoint Заданное значение выхода системы.
     * @param epsilon Допустимая абсолютная ошибка.
     * @param maxSteps Максимальное количество шагов моделирования.
     * @param initialValue Начальное значение выхода модели.
     * @return Структура с результатами моделирования.
     */
    SimulationResult runUntil(
        double setpoint,
        double epsilon,
        int maxSteps,
        double initialValue = 0.0
    );
};

#endif