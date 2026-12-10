/**
 * @file Simulation.h
 * @brief Логика симуляции замкнутой САУ.
 */
#pragma once
#include "Model.h"          // Из ЛР1
#include "PIDController.h"
#include <vector>

enum class SimMode {
    FIXED_STEPS,   ///< Режим А: фиксированное число шагов
    CONVERGENCE    ///< Режим Б: до достижения заданной ошибки
};

struct DataRow {
    int step;
    double target;
    double y;
    double u;
    double error;
};

/**
 * @brief Запускает цикл управления.
 * @param model Указатель на модель объекта (из ЛР1).
 * @param pid Настроенный ПИД-регулятор.
 * @param target Уставка (желаемая температура).
 * @param mode Режим работы (А или Б).
 * @param limit_steps Ограничение шагов.
 * @param epsilon Допустимая ошибка для режима Б.
 */
std::vector<DataRow> runSimulation(Model* model, PIDController& pid, 
                                   double target, SimMode mode, 
                                   int limit_steps = 1000, double epsilon = 0.05);