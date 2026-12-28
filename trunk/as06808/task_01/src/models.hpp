#pragma once

#include <memory>
#include <string>

/**
 * @file models.hpp
 * @brief Дискретные модели объекта управления (вариант 8, ПР №1).
 *
 * Все модели реализуют общий интерфейс Model и хранят собственное состояние,
 * поэтому консольный интерфейс и генератор сигналов от них не зависят.
 */

/// Абстрактная модель: начальное значение, шаг моделирования, текущий выход.
class Model {
public:
    virtual ~Model() = default;

    /// Задать начальное значение выхода и сбросить историю.
    virtual void reset(double y0) = 0;

    /// Выполнить шаг: подать управление u, получить y(tau + 1).
    virtual double advance(double u) = 0;

    /// Текущее значение выхода (без выполнения шага).
    virtual double value() const noexcept = 0;

    /// Название модели для консоли и отчёта.
    virtual std::string label() const = 0;
};

/**
 * @brief Линейная модель 1.8.
 *
 * y(tau + 1) = a1 * y(tau) + a2 * y(tau - 1) + b1 * u(tau) + b2 * u(tau - 1)
 */
class LinearModel final : public Model {
public:
    LinearModel(double a1, double a2, double b1, double b2);

    void reset(double y0) override;
    double advance(double u) override;
    double value() const noexcept override;
    std::string label() const override;

private:
    double a1_;
    double a2_;
    double b1_;
    double b2_;

    double y_ = 0.0;
    double previousY_ = 0.0;
    double previousU_ = 0.0;
};

/**
 * @brief Нелинейная модель с насыщением исполнительного механизма.
 *
 * y(tau + 1) = a * y(tau) + b * sat(u(tau)),
 * sat(u) ограничивает вход интервалом [lower, upper].
 */
class SaturatedModel final : public Model {
public:
    SaturatedModel(double a, double b, double lower, double upper);

    void reset(double y0) override;
    double advance(double u) override;
    double value() const noexcept override;
    std::string label() const override;

    /// Функция насыщения (доступна также для тестов и отчёта).
    static double clampToLimits(double u, double lower, double upper);

private:
    double a_;
    double b_;
    double lower_;
    double upper_;

    double y_ = 0.0;
};

/**
 * @brief Модель 3.6: dy/dt = a * y^3 + b * u.
 *
 * Интегрируется методом Эйлера с шагом dt:
 * y(tau + 1) = y(tau) + dt * (a * y(tau)^3 + b * u(tau)).
 */
class CubicModel final : public Model {
public:
    CubicModel(double a, double b, double dt);

    void reset(double y0) override;
    double advance(double u) override;
    double value() const noexcept override;
    std::string label() const override;

private:
    double a_;
    double b_;
    double dt_;

    double y_ = 0.0;
};

/// Создать модель по номеру пункта меню: 1 - линейная, 2 - насыщение, 3 - кубическая.
std::unique_ptr<Model> makeModel(int number);
