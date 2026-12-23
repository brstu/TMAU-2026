/**
 * @file PlantFactory.h
 * @brief Создание объектов управления и ПИД-регуляторов по умолчанию.
 */
#ifndef PLANT_FACTORY_H
#define PLANT_FACTORY_H

#include <memory>
#include <string>

#include "Model.h"
#include "PidController.h"

/// @brief Доступные объекты управления (вариант 19).
enum class PlantType {
    Linear = 1,       ///< Линейная модель 1.9
    Nonlinear = 2,    ///< Нелинейная модель 2.3
    DiffEquation = 3  ///< Дифференциальное уравнение 3.7
};

/**
 * @brief Создать объект управления с параметрами по умолчанию.
 *
 * | Объект | Параметры |
 * |--------|-----------|
 * | 1.9 | a1=0.6, a2=0.2, a3=0.05, b1=0.3 (коэффициент передачи 2) |
 * | 2.3 | a1=0.8, b1=0.005, c1=0.5 |
 * | 3.7 | a=-1, b=0.5, dt=0.1 |
 */
std::unique_ptr<Model> makePlant(PlantType type);

/**
 * @brief Параметры ПИД-регулятора, настроенные для данного объекта.
 *
 * Коэффициенты получены методом последовательного подбора (см. отчёт).
 * Шаг @c dt берётся у объекта; ограничение выхода — [0, 100].
 */
PidParams defaultPid(PlantType type);

/// @brief Короткое имя для файлов и графиков, например "Linear_1_9".
std::string plantLabel(PlantType type);

#endif // PLANT_FACTORY_H
