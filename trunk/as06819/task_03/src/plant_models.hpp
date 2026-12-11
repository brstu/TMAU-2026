/**
 * @file plant_models.hpp
 * @brief Объявление интерфейса и математических моделей объектов управления (Вариант 20).
 */

#pragma once

#include <stdexcept>
#include <string_view>

namespace lab03 {

/**
 * @class PlantDomainError
 * @brief Исключение, выбрасываемое при некорректных параметрах или переполнении состояния объекта.
 */
class PlantDomainError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @class IControlledPlant
 * @brief Базовый абстрактный интерфейс объекта управления (Plant) для САУ.
 */
class IControlledPlant {
public:
    virtual ~IControlledPlant() = default;

    /**
     * @brief Выполняет один дискретный шаг расчёта выходной переменной объекта.
     * @param controlSignal Текущее управляющее воздействие u(tau).
     * @param timeStep Шаг дискретизации по времени delta_t (> 0).
     * @return Новое значение регулируемой переменной y(tau + 1).
     */
    virtual double step(double controlSignal, double timeStep) = 0;

    /**
     * @brief Возвращает текущее состояние объекта y(tau).
     * @return Текущая температура / выходная величина.
     */
    virtual double currentOutput() const noexcept = 0;

    /**
     * @brief Сбрасывает внутреннее состояние и историю входов объекта к начальному значению.
     * @param initialOutput Начальное состояние y0.
     */
    virtual void reset(double initialOutput) = 0;

    /**
     * @brief Возвращает текстовое наименование модели объекта управления.
     * @return Строковое представление названия модели.
     */
    virtual std::string_view description() const noexcept = 0;
};

/**
 * @class LinearDelayPlant110
 * @brief Линейная дискретная модель с запаздыванием управления (Вариант 20, Модель 1.10).
 * @details Реализует разностное уравнение: y(tau+1) = a1*y(tau) + b1*u(tau) + b2*u(tau-2).
 */
class LinearDelayPlant110 final : public IControlledPlant {
public:
    /**
     * @brief Конструирует линейную модель 1.10 с заданными коэффициентами.
     * @param a1 Коэффициент инерционности по выходу.
     * @param b1 Коэффициент усиления по текущему управлению u(tau).
     * @param b2 Коэффициент усиления по задержанному управлению u(tau-2).
     * @param initialOutput Начальное значение состояния y0.
     */
    LinearDelayPlant110(double a1, double b1, double b2, double initialOutput = 0.0);

    double step(double controlSignal, double timeStep) override;
    double currentOutput() const noexcept override;
    void reset(double initialOutput) override;
    std::string_view description() const noexcept override;

private:
    double a1_;
    double b1_;
    double b2_;
    double yCurr_;
    double uPrev1_{0.0};
    double uPrev2_{0.0};
};


/**
 * @class NonlinearCosLogPlant24
 * @brief Нелинейная дискретная модель с косинусной и логарифмической связями (Вариант 20, Модель 2.4).
 * @details Реализует уравнение: y(tau+1) = a*y(tau)*cos(y(tau)) + b*ln(1 + |u(tau)|).
 */
class NonlinearCosLogPlant24 final : public IControlledPlant {
public:
    /**
     * @brief Конструирует нелинейную модель 2.4.
     * @param a Коэффициент нелинейной обратной связи.
     * @param b Коэффициент передачи по логарифмическому каналу управления.
     * @param initialOutput Начальное состояние y0.
     */
    NonlinearCosLogPlant24(double a, double b, double initialOutput = 0.0);

    double step(double controlSignal, double timeStep) override;
    double currentOutput() const noexcept override;
    void reset(double initialOutput) override;
    std::string_view description() const noexcept override;

private:
    double a_;
    double b_;
    double yCurr_;
};

/**
 * @class DifferentialQuadraticPlant38
 * @brief Непрерывный объект с линейно-квадратичным затуханием, интегрируемый методом Эйлера (Модель 3.8).
 * @details Аппроксимирует ОДУ: dy/dt = -a1*y - a2*y^2 + b*u.
 */
class DifferentialQuadraticPlant38 final : public IControlledPlant {
public:
    /**
     * @brief Конструирует дифференциальную модель 3.8.
     * @param a1 Коэффициент линейной теплоотдачи.
     * @param a2 Коэффициент квадратичного затухания.
     * @param b Коэффициент эффективности нагревателя.
     * @param initialOutput Начальная температура y0.
     */
    DifferentialQuadraticPlant38(double a1, double a2, double b, double initialOutput = 0.0);

    double step(double controlSignal, double timeStep) override;
    double currentOutput() const noexcept override;
    void reset(double initialOutput) override;
    std::string_view description() const noexcept override;

private:
    double a1_;
    double a2_;
    double b_;
    double yCurr_;
};

} // namespace lab03
