#pragma once
#include <map>

/** @brief Ступенчатая уставка. Изменение на шаге k действует при вычислении выхода k. */
class SetpointSchedule {
public:
    /** @brief Начальное значение действует с нулевой точки. */
    explicit SetpointSchedule(double initial);
    /** @brief Добавляет изменение на положительном шаге. Повтор шага запрещён. */
    void addChange(int step, double target);
    /** @return Последнее заданное значение на указанном шаге. */
    double at(int step) const;
    /** @return Шаг последней запланированной смены уставки. */
    int lastChange() const;
private:
    std::map<int, double> targets;
};
