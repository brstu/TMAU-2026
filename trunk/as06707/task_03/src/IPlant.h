#pragma once
#include <string>

/**
 * @brief Интерфейс объекта управления.
 */
class IPlant {
public:
    virtual ~IPlant() = default;

    /// Сброс в начальное состояние.
    virtual void reset() = 0;

    /// Один шаг объекта: управление + возмущение.
    virtual double update(double control, double disturbance = 0.0) = 0;

    /// Текущее значение выхода y.
    virtual double get_output() const = 0;

    /// Имя модели.
    virtual std::string get_name() const = 0;
};