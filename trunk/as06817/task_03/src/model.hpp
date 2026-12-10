#ifndef TASK03_AS06817_MODEL_HPP
#define TASK03_AS06817_MODEL_HPP

#include <string>

/// @file model.hpp
/// Абстрактный объект управления (Plant).

/// Интерфейс объекта управления, доставшегося по варианту 17 из ЛР №1.
/// Объект хранит собственное состояние, поэтому один такт управления
/// сводится к вызову step(u): модель сама запоминает y[t-1], u[t-1] и т. д.
class Model {
public:
    virtual ~Model() = default;

    /// Название объекта управления для вывода в консоль.
    virtual std::string name() const = 0;

    /// Выполняет один шаг модели при управляющем воздействии u.
    /// @return новое значение выходной (регулируемой) величины y.
    virtual double step(double u) = 0;

    /// Сбрасывает состояние объекта в начальные условия.
    virtual void reset() = 0;

    /// Текущее значение выходной величины y.
    virtual double get_y() const = 0;
};

#endif
