#pragma once
#include <string>

/**
 * @brief Интерфейс объекта управления (Plant).
 */
class IPlant {
public:
    virtual ~IPlant() = default;
    
    /** @brief Шаг модели. @param u Входное воздействие. @return Текущий выход y. */
    virtual double update(double u) = 0;
    
    /** @brief Сброс в начальное состояние. @param start_val Начальное значение. */
    virtual void reset(double start_val) = 0;
    
    /** @brief Получить текущее значение выхода. */
    virtual double get_output() const = 0;
    
    /** @brief Имя модели. */
    virtual std::string get_name() const = 0;
};