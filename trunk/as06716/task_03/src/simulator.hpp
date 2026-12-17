/**
 * @file simulator.hpp
 * @brief Замкнутая система "ПИД-регулятор + объект" и два режима симуляции.
 */
#pragma once

#include <vector>

#include "models.hpp"
#include "pid.hpp"


constexpr int MAX_STEPS = 100000;   ///< максимально допустимое число шагов симуляции

/// @brief Одна строка результатов симуляции.
struct Sample {
    int tau = 0;        ///< номер шага
    double t = 0.0;     ///< время tau * dt
    double g = 0.0;     ///< заданное значение
    double u = 0.0;     ///< управляющее воздействие, поданное на объект на этом шаге
    double y = 0.0;     ///< выход объекта после шага
    double e = 0.0;     ///< ошибка регулирования g - y
};

/// @brief Режим проведения симуляции.
enum class Mode {
    FixedSteps,   ///< режим А: ровно n шагов
    Tolerance     ///< режим Б: до тех пор, пока |e| не станет не больше epsilon
};

/// @brief Параметры режима симуляции.
struct SimConfig {
    Mode mode = Mode::FixedSteps;
    int steps = 50;           ///< число шагов n (режим А)
    double epsilon = 0.01;    ///< допустимая абсолютная ошибка (режим Б)
};

/// @brief Результат симуляции.
struct SimResult {
    std::vector<Sample> samples;   ///< строки tau = 0, 1, ...; строка 0 - начальное состояние
    bool converged = false;        ///< режим Б: |e| <= epsilon достигнуто за MAX_STEPS шагов
};

/**
 * @brief Запускает замкнутую систему регулирования.
 *
 * На каждом шаге ошибка e = g - y подаётся на регулятор, его выход u подаётся
 * на объект. Строка tau = 0 описывает начальное состояние (u = 0).
 *
 * - Режим А: выполняется ровно config.steps шагов.
 * - Режим Б: шаги выполняются, пока |e| > config.epsilon; не более MAX_STEPS шагов.
 *
 * @param model объект управления
 * @param pid регулятор
 * @param setpoint заданное значение g
 * @param config режим и его параметры
 */
SimResult simulate(Model& model, PidController& pid, double setpoint, const SimConfig& config);
