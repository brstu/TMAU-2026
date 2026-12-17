/**
 * @file models.hpp
 * @brief Объекты управления (Plant) из практической работы №1.
 *
 * Все модели имеют общий интерфейс Model: на вход подаётся управляющее
 * воздействие u, на выходе - регулируемая величина y (температура).
 */
#pragma once

#include <array>
#include <string>


/**
 * @brief Абстрактный объект управления.
 */
class Model {
public:
    virtual ~Model() = default;

    /**
     * @brief Выполняет один шаг симуляции.
     * @param u управляющее воздействие на текущем шаге
     * @return новое значение выхода y
     */
    virtual double step(double u) = 0;

    /// @brief Текущее значение выхода y (измеряемая величина).
    virtual double output() const = 0;

    /// @brief Название модели.
    virtual std::string name() const = 0;

    /// @brief Шаг квантования по времени, с. Для дискретных моделей он равен 1.
    virtual double sampleTime() const { return 1.0; }
};


/**
 * @brief Model 1.6: y(t+1) = a1*y(t) + a2*y(t-1) + a3*y(t-2) + b*u(t).
 */
class LinearModel16 : public Model {
public:
    /// @brief Задаёт коэффициенты модели, начальные условия нулевые.
    LinearModel16(double a1, double a2, double a3, double b);

    double step(double u) override;
    double output() const override;
    std::string name() const override;

private:
    double a1_;
    double a2_;
    double a3_;
    double b_;
    std::array<double, 3> history_{};   // y[t], y[t-1], y[t-2]
};


/**
 * @brief Model 2.10: y(t+1) = a*tanh(y(t)) + b*u(t)^3.
 */
class NonlinearModel210 : public Model {
public:
    /// @brief Задаёт коэффициенты модели, начальное условие нулевое.
    NonlinearModel210(double a, double b);

    double step(double u) override;
    double output() const override;
    std::string name() const override;

private:
    double a_;
    double b_;
    double y_ = 0.0;
};


/**
 * @brief Model 3.4: dy/dt = -a*y^2 + u, метод Эйлера.
 *
 * В практической работе №1 модель была автономной (dy/dt = -a*y^2) и не зависела от u.
 * Чтобы ПИД-регулятор мог влиять на объект, в правую часть добавлено
 * управляющее воздействие u. При u = 0 модель совпадает с моделью из практической работы №1.
 */
class DiffModel34 : public Model {
public:
    /// @brief Задаёт коэффициент a, шаг dt и начальное условие y0.
    DiffModel34(double a, double dt, double y0);

    double step(double u) override;
    double output() const override;
    std::string name() const override;
    double sampleTime() const override;

private:
    double a_;
    double dt_;
    double y_;
};
