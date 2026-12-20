#ifndef MODEL_H
#define MODEL_H

#include <iostream>
#include <memory>
#include <string>

/** @brief Базовый интерфейс объекта управления варианта 14. */
class Model {
private:
    double y = 0.0;
protected:
    /** @brief Устанавливает текущий выход модели. */
    void setOutput(double value) { y = value; }
public:
    virtual ~Model() = default;
    /** @brief Вычисляет следующий отсчёт по текущему управляющему воздействию. */
    virtual double step(double u) = 0;
    /** @brief Возвращает исходные начальные условия, включая память модели. */
    virtual void reset() = 0;
    /** @brief Название модели для консольного меню. */
    virtual std::string name() const = 0;
    /** @brief Номер модели в лабораторной работе №1. */
    virtual std::string code() const = 0;
    /** @brief Копирует объект для разомкнутого эксперимента. */
    virtual std::unique_ptr<Model> clone() const = 0;
    /** @brief Считывает коэффициенты объекта из потока. */
    virtual void readParameters(std::istream&, std::ostream&) = 0;
    /** @brief Интервал между соседними отсчётами. */
    virtual double timeStep() const { return 1.0; }
    /** @brief Текущее значение выхода объекта. */
    double output() const { return y; }
};
#endif
