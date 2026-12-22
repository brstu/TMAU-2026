#pragma once

#include <memory>

#include "IPlant.h"

namespace tmau::control {

/**
 * @file PlantFactory.h
 * @brief Фабрика объектов управления и параметры по умолчанию.
 */

/**
 * @brief Набор параметров, рекомендуемых для конкретного объекта.
 *
 * Значения получены последовательной настройкой в лабораторной работе №3
 * и используются как исходные в демонстрационных сценариях.
 */
struct PlantDefaults {
    PlantKind kind;        ///< Вид объекта.
    PidGains gains;        ///< Настроенные коэффициенты ПИД-регулятора.
    double setpoint;       ///< Типовое задание для демонстрации.
    double sampleTime;     ///< Шаг квантования по умолчанию.
};

/**
 * @brief Получить параметры по умолчанию для объекта.
 * @param kind Вид объекта.
 * @return Ссылка на статическую структуру с параметрами.
 */
const PlantDefaults& defaultsFor(PlantKind kind);

/**
 * @brief Создать объект управления с параметрами варианта 3.
 * @param kind Вид объекта.
 * @param sampleTime Шаг квантования; 0 — взять значение по умолчанию.
 * @return Указатель на конкретную реализацию IPlant.
 * @throws std::invalid_argument Для неизвестного вида или неположительного T0.
 */
std::unique_ptr<IPlant> createPlant(PlantKind kind, double sampleTime = 0.0);

}  // namespace tmau::control
