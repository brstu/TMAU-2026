/**
 * @file Plant.h
 * @brief Интерфейс объекта управления и фабрика моделей варианта 2.
 */

#pragma once

#include <memory>
#include <string>

/**
 * @class IPlant
 * @brief Абстрактный интерфейс дискретного объекта с одним входом u и одним выходом y.
 */
class IPlant
{
public:
    virtual ~IPlant() = default;

    /**
     * @brief Выполняет один шаг объекта при заданном управляющем воздействии.
     * @param u Управляющее воздействие на текущем шаге.
     * @return Новое значение выходной величины.
     */
    virtual double processStep(double u) = 0;

    /**
     * @brief Возвращает текущее значение выхода объекта без выполнения шага.
     * @return Текущее значение выходной величины.
     */
    virtual double getState() const = 0;

    /**
     * @brief Сбрасывает внутреннее состояние объекта в нулевое.
     */
    virtual void resetState() = 0;

    /**
     * @brief Возвращает имя модели объекта.
     * @return Строка с именем модели.
     */
    virtual std::string getName() const = 0;

    /**
     * @brief Возвращает уравнение объекта в текстовом виде.
     * @return Строка с уравнением модели.
     */
    virtual std::string getEquation() const = 0;
};

/**
 * @enum PlantKind
 * @brief Перечисление доступных объектов управления варианта 2.
 */
enum class PlantKind
{
    Model12, ///< Линейная модель с задержкой управления.
    Model24, ///< Нелинейная логарифмическая модель.
    Model36 ///< Дифференциальная модель с кубическим членом.
};

/**
 * @class PlantFactory
 * @brief Фабрика создания объектов управления по их типу.
 */
class PlantFactory
{
public:
    /**
     * @brief Создаёт объект управления заданного типа.
     * @param kind Тип объекта.
     * @param a Коэффициент при состоянии.
     * @param b Коэффициент при входе.
     * @param extra Задержка k для модели 1.2 или шаг dt для модели 3.6.
     * @return Указатель на созданный объект.
     */
    static std::unique_ptr<IPlant> create(PlantKind kind, double a, double b, double extra);
};