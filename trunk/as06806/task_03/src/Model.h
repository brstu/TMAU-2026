/**
 * @file Model.h
 * @brief Базовый интерфейс дискретных объектов управления (ПР №3, вариант 9).
 * @author Жуков А. А., АС-68, as06806
 */

#pragma once

#include <string>

/**
 * @interface Model
 * @brief Полиморфный контракт динамического звена для замкнутого контура САУ.
 */
class Model {
public:
    virtual ~Model() = default;

    /**
     * @brief Сбрасывает накопленное состояние объекта в исходную точку.
     */
    virtual void reset() = 0;

    /**
     * @brief Вычисляет отклик объекта на очередном такте дискретизации.
     * @param controlSignal Текущее управляющее воздействие u(tau).
     * @return Обновлённый выходной сигнал y(tau + 1).
     */
    virtual double step(double controlSignal) = 0;

    /**
     * @brief Полное русскоязычное наименование динамического звена.
     */
    virtual std::string name() const = 0;

    /**
     * @brief Идентификатор звена без пробелов и кириллицы для CSV-заголовка.
     */
    virtual std::string csvName() const = 0;

    /**
     * @brief Строковое представление разностного или численного уравнения.
     */
    virtual std::string equation() const = 0;
};
