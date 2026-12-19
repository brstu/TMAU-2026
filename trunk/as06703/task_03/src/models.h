/**
 * @file models.h
 * @brief Математические модели объектов управления (вариант 4).
 */

#ifndef MODELS_H
#define MODELS_H

#include <memory>
#include <string>

/**
 * @brief Базовый абстрактный класс объекта управления.
 */
class Model {
public:
    virtual ~Model() = default;

    /**
     * @brief Вычислить следующее значение выхода объекта.
     * @param yCurrent Текущее значение y(tau).
     * @param yPrevious Предыдущее значение y(tau-1).
     * @param uCurrent Текущее управляющее воздействие u(tau).
     * @param uPrevious Предыдущее управляющее воздействие u(tau-1).
     * @param deltaT Шаг интегрирования.
     * @return Значение y(tau+1).
     */
    virtual double nextStep(double yCurrent,
                            double yPrevious,
                            double uCurrent,
                            double uPrevious,
                            double deltaT) const = 0;

    /**
     * @brief Имя модели для вывода.
     */
    virtual std::string name() const = 0;
};

/**
 * @brief Model 1.4 — дискретный интегратор с потерями.
 * y(tau+1) = a*y(tau) + b*(u(tau) - u(tau-1)).
 */
class Model14 : public Model {
private:
    double a;
    double b;

public:
    Model14(double aValue, double bValue);
    double nextStep(double yCurrent, double yPrevious,
                    double uCurrent, double uPrevious,
                    double deltaT) const override;
    std::string name() const override;
};

/**
 * @brief Model 2.6 — асимметричная полиномиальная модель.
 * y(tau+1) = a1*y(tau)^3 - a2*y(tau-1) + b*u(tau)^2.
 */
class Model26 : public Model {
private:
    double a1;
    double a2;
    double b;

public:
    Model26(double a1Value, double a2Value, double bValue);
    double nextStep(double yCurrent, double yPrevious,
                    double uCurrent, double uPrevious,
                    double deltaT) const override;
    std::string name() const override;
};

/**
 * @brief Model 3.8 — линейно-квадратичное затухание (метод Эйлера).
 * dy/dt = -a1*y - a2*y^2 + b*u.
 */
class Model38 : public Model {
private:
    double a1;
    double a2;
    double b;

public:
    Model38(double a1Value, double a2Value, double bValue);
    double nextStep(double yCurrent, double yPrevious,
                    double uCurrent, double uPrevious,
                    double deltaT) const override;
    std::string name() const override;
};

/**
 * @brief Фабрика моделей по номеру варианта выбора (1..3).
 * @param choice 1 — Model 1.4, 2 — Model 2.6, 3 — Model 3.8.
 * @param deltaT Выходной шаг интегрирования (для Model 3.8).
 */
std::unique_ptr<Model> createModel(int choice, double& deltaT);

#endif