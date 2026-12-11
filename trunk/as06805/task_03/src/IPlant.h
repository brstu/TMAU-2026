#pragma once

#include <string>

#include "ControlTypes.h"

namespace tmau::control {

/**
 * @file IPlant.h
 * @brief Абстрактный интерфейс объекта управления.
 */

/**
 * @brief Базовый интерфейс дискретного объекта управления.
 *
 * Объект получает управляющее воздействие @p control и возвращает выход
 * после одного шага квантования. Реализации хранят собственное состояние
 * и обязаны корректно сбрасываться методом reset().
 */
class IPlant {
public:
    virtual ~IPlant() = default;

    /**
     * @brief Выполнить один шаг модели.
     * @param control Управляющее воздействие u[k].
     * @return Выход объекта y[k+1].
     */
    virtual double step(double control) = 0;

    /**
     * @brief Вернуть объект в начальное состояние (нулевой выход).
     */
    virtual void reset() = 0;

    /**
     * @brief Текущий выход объекта.
     * @return Значение y[k] после последнего шага.
     */
    virtual double output() const = 0;

    /**
     * @brief Вид объекта.
     * @return Одно из значений PlantKind.
     */
    virtual PlantKind kind() const = 0;

    /**
     * @brief Шаг квантования объекта.
     * @return T0 в секундах.
     */
    virtual double sampleTime() const = 0;

    /**
     * @brief Текстовое описание разностного уравнения.
     * @return Строка с коэффициентами модели.
     */
    virtual std::string description() const = 0;
};

}  // namespace tmau::control
