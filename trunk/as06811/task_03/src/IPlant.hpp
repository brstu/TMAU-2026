/**
 * @file IPlant.hpp
 * @brief Базовый интерфейс динамического объекта управления.
 */

#pragma once

#include <string>

namespace tmau::as06811 {

/**
 * @class IPlant
 * @brief Единый программный интерфейс объекта управления замкнутой САУ.
 */
class IPlant {
public:
    /** @brief Виртуальный деструктор интерфейса. */
    virtual ~IPlant() = default;

    /**
     * @brief Вычисляет следующий отсчёт выхода объекта при заданном управлении.
     * @param controlSignal Текущее управляющее воздействие u(tau).
     * @return Значение регулируемой величины y(tau + 1).
     */
    virtual double advance(double controlSignal) = 0;

    /**
     * @brief Приводит внутренние буферы состояния объекта к нулевым начальным условиям.
     */
    virtual void restart() = 0;

    /**
     * @brief Возвращает человекочитаемое наименование объекта на русском языке.
     * @return Наименование модели для вывода в терминале.
     */
    virtual std::string title() const = 0;

    /**
     * @brief Возвращает безопасный ASCII-идентификатор модели для CSV-заголовка.
     * @return Короткий строковый тег модели.
     */
    virtual std::string slug() const = 0;

    /**
     * @brief Формирует строковое представление разностного уравнения модели.
     * @return Текстовая формула модели с текущими коэффициентами.
     */
    virtual std::string describeFormula() const = 0;
};

} // namespace tmau::as06811
