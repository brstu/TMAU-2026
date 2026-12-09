/**
 * @file PlantModels.h
 * @brief Объявления объектов управления варианта 2 из лабораторной работы №1.
 */

#pragma once

#include "Plant.h"

#include <queue>
#include <string>

/**
 * @class Model12Plant
 * @brief Линейная модель 1.2 с чистой задержкой управления: y(t+1) = a*y(t) + b*u(t-k).
 */
class Model12Plant : public IPlant
{
public:
    /**
     * @brief Конструирует линейную модель с задержкой.
     * @param aVal Коэффициент при состоянии.
     * @param bVal Коэффициент при входе.
     * @param kVal Задержка управления в шагах.
     */
    Model12Plant(double aVal, double bVal, int kVal);

    double processStep(double u) override;
    double getState() const override;
    void resetState() override;
    std::string getName() const override;
    std::string getEquation() const override;

private:
    double a; ///< Коэффициент при состоянии.
    double b; ///< Коэффициент при входе.
    int k; ///< Задержка управления в шагах.
    double y = 0.0; ///< Текущее значение выхода.
    std::queue<double> uHistory; ///< Очередь прошлых воздействий для задержки.
};

/**
 * @class Model24Plant
 * @brief Нелинейная модель 2.4: y(t+1) = a*y(t)*cos(y(t)) + b*ln(1 + |u(t)|).
 */
class Model24Plant : public IPlant
{
public:
    /**
     * @brief Конструирует нелинейную логарифмическую модель.
     * @param aVal Коэффициент при состоянии.
     * @param bVal Коэффициент при входе.
     */
    Model24Plant(double aVal, double bVal);

    double processStep(double u) override;
    double getState() const override;
    void resetState() override;
    std::string getName() const override;
    std::string getEquation() const override;

private:
    double a; ///< Коэффициент при состоянии.
    double b; ///< Коэффициент при входе.
    double y = 0.0; ///< Текущее значение выхода.
};

/**
 * @class Model36Plant
 * @brief Дифференциальная модель 3.6: dy/dt = a*y^3 + b*u, интегрирование методом Эйлера.
 */
class Model36Plant : public IPlant
{
public:
    /**
     * @brief Конструирует дифференциальную модель с кубическим членом.
     * @param aVal Коэффициент при кубическом члене.
     * @param bVal Коэффициент при входе.
     * @param dtVal Шаг интегрирования метода Эйлера.
     */
    Model36Plant(double aVal, double bVal, double dtVal);

    double processStep(double u) override;
    double getState() const override;
    void resetState() override;
    std::string getName() const override;
    std::string getEquation() const override;

private:
    double a; ///< Коэффициент при кубическом члене.
    double b; ///< Коэффициент при входе.
    double dt; ///< Шаг интегрирования метода Эйлера.
    double y = 0.0; ///< Текущее значение выхода.
};