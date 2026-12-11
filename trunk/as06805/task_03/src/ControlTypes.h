#pragma once

#include <string>

/**
 * @file ControlTypes.h
 * @brief Общие перечисления и структуры системы управления.
 *
 * В файле собраны типы, которые используются всеми модулями лабораторной
 * работы: вид объекта управления, режим симуляции, закон регулирования,
 * коэффициенты ПИД-регулятора и ограничения исполнительного устройства.
 */

namespace tmau::control {

/**
 * @brief Объект управления, взятый из лабораторной работы №1 (вариант 3).
 */
enum class PlantKind {
    LinearSecondOrder,  ///< Model 1.3 — линейное инерционное звено второго порядка.
    Friction,           ///< Model 2.5 — нелинейный объект с экспоненциальным трением.
    FirstOrderOde       ///< Model 3.7 — дифференциальное уравнение, метод Эйлера.
};

/**
 * @brief Режим проведения симуляции.
 */
enum class SimulationMode {
    FixedSteps,    ///< Режим А: строго заданное число шагов n.
    UntilSettled   ///< Режим Б: остановка по |e| <= epsilon с подтверждением.
};

/**
 * @brief Используемый закон регулирования.
 */
enum class ControllerLaw {
    P,    ///< Пропорциональный регулятор.
    PI,   ///< Пропорционально-интегральный регулятор.
    PID   ///< Пропорционально-интегрально-дифференциальный регулятор.
};

/**
 * @brief Коэффициенты ПИД-регулятора.
 */
struct PidGains {
    double kp = 0.0;  ///< Пропорциональный коэффициент Kp.
    double ki = 0.0;  ///< Интегральный коэффициент Ki.
    double kd = 0.0;  ///< Дифференциальный коэффициент Kd.
};

/**
 * @brief Физические ограничения управляющего сигнала.
 */
struct ActuatorLimits {
    double min = 0.0;   ///< Нижняя граница u (например, 0 % мощности).
    double max = 10.0;  ///< Верхняя граница u (например, 10 В или 100 %).
};

/**
 * @brief Строковое имя объекта управления.
 * @param kind Вид объекта.
 * @return Короткое имя для CSV и интерфейса командной строки.
 */
inline std::string toString(PlantKind kind) {
    switch (kind) {
    case PlantKind::LinearSecondOrder:
        return "linear";
    case PlantKind::Friction:
        return "friction";
    case PlantKind::FirstOrderOde:
        return "ode";
    }
    return "unknown";
}

/**
 * @brief Строковое имя режима симуляции.
 * @param mode Режим.
 * @return "A" или "B".
 */
inline std::string toString(SimulationMode mode) {
    return mode == SimulationMode::FixedSteps ? "A" : "B";
}

/**
 * @brief Строковое имя закона регулирования.
 * @param law Закон.
 * @return "P", "PI" или "PID".
 */
inline std::string toString(ControllerLaw law) {
    switch (law) {
    case ControllerLaw::P:
        return "P";
    case ControllerLaw::PI:
        return "PI";
    case ControllerLaw::PID:
        return "PID";
    }
    return "unknown";
}

/**
 * @brief Человекочитаемое название объекта для консоли и отчёта.
 * @param kind Вид объекта.
 * @return Название модели из ЛР №1.
 */
inline std::string plantDisplayName(PlantKind kind) {
    switch (kind) {
    case PlantKind::LinearSecondOrder:
        return "Model 1.3 (Linear 2nd order)";
    case PlantKind::Friction:
        return "Model 2.5 (Nonlinear friction)";
    case PlantKind::FirstOrderOde:
        return "Model 3.7 (ODE, Euler)";
    }
    return "Unknown plant";
}

}  // namespace tmau::control
