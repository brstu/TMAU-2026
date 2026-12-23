#pragma once
/**
 * @file PlantFactory.h
 * @brief Фабрика объектов управления варианта 13 и готовые наборы настроек ПИД.
 */

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "Model.h"
#include "PidController.h"

namespace tmau::as06801 {

/// @brief Идентификатор объекта управления варианта 13.
enum class PlantKind {
    Linear13,   ///< Model 1.3 — линейная система второго порядка.
    Relay27,    ///< Model 2.7 — реле с гистерезисом.
    Decay31     ///< Model 3.1 — линейный распад, метод Эйлера.
};

/// @brief Описание предустановки для запуска из командной строки.
struct PlantPreset {
    PlantKind kind;        ///< Тип объекта.
    std::string cliName;   ///< Имя для --plant.
    std::string label;     ///< Название для отчёта.
    double setpoint;       ///< Рекомендуемое задание.
    double initialOutput;  ///< Начальное значение выхода.
    double dt;             ///< Шаг квантования.
    PidParams pid;         ///< Коэффициенты ПИД-регулятора.
};

/**
 * @brief Создаёт объект управления выбранного типа с параметрами по умолчанию.
 * @param kind Тип объекта.
 * @return Указатель на базовый класс Model.
 */
std::unique_ptr<Model> makeDefaultPlant(PlantKind kind);

/// @brief Все предустановки варианта 13 (1.3, 2.7, 3.1).
std::vector<PlantPreset> defaultPresets();

/**
 * @brief Ищет предустановку по имени --plant ("1.3", "2.7", "3.1").
 * @param presets Список предустановок.
 * @param name Имя объекта.
 * @return nullptr, если имя не распознано.
 */
const PlantPreset* findPreset(const std::vector<PlantPreset>& presets, std::string_view name);

}  // namespace tmau::as06801
