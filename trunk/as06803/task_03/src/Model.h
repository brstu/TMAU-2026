#pragma once
/// @file Model.h
/// Модели варианта 8 с параметрами по умолчанию из второй работы.
#include <cmath>

/// Объект управления с памятью на один предыдущий такт.
class Model {
public:
    virtual ~Model() = default;
    /// Вычисляет y[k+1] по y[k], y[k-1], u[k], u[k-1] и периоду в секундах.
    virtual double nextStep(double y, double previousY, double u,
                            double previousU, double dt) const = 0;
};

/// Модель 1.8 с задержкой входного и выходного сигналов.
class LinearModel18 final : public Model {
    double a1_;
    double a2_;
    double b1_;
    double b2_;
public:
    /// Задаёт коэффициенты объекта для одного опыта.
    explicit LinearModel18(double a1 = 0.5, double a2 = 0.2, double b1 = 0.3, double b2 = 0.1)
        : a1_(a1), a2_(a2), b1_(b1), b2_(b2) {}

    /// Вычисляет очередной отсчёт по авторегрессии второго порядка.
    double nextStep(double y, double previousY, double u, double previousU, double) const override {
        return a1_ * y + a2_ * previousY + b1_ * u + b2_ * previousU;
    }
};

/// Модель 2.10 с кубической зависимостью от управления.
class NonlinearModel210 final : public Model {
    double a_;
    double b_;
public:
    /// Задаёт коэффициенты объекта для одного опыта.
    explicit NonlinearModel210(double a = 0.8, double b = 0.2)
        : a_(a), b_(b) {}

    /// Применяет гиперболический тангенс к текущей температуре.
    double nextStep(double y, double, double u, double, double) const override {
        return a_ * std::tanh(y) + b_ * u*u*u;
    }
};

/// Модель 3.2 с постоянным входом в течение одного такта.
class DifferentialModel32 final : public Model {
    double b_;
public:
    /// Задаёт коэффициенты объекта для одного опыта.
    explicit DifferentialModel32(double b = 0.5)
        : b_(b) {}

    /// Выполняет явный шаг Эйлера для dy/dt = bu.
    double nextStep(double y, double, double u, double, double dt) const override {
        return y + dt*b_ * u;
    }
};
