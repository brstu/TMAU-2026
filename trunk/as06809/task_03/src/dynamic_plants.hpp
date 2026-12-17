/**
 * @file dynamic_plants.hpp
 * @brief Объявление базового интерфейса и математических моделей объектов управления (Вариант 16).
 */

#pragma once

#include <stdexcept>
#include <string_view>

namespace var16_sau {

/**
 * @class ModelDomainException
 * @brief Исключение при некорректных коэффициентах, шаге времени или переполнении состояния объекта.
 */
class ModelDomainException final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @class DynamicPlantBase
 * @brief Абстрактный полиморфный интерфейс объекта управления для замкнутой САУ.
 */
class DynamicPlantBase {
public:
    virtual ~DynamicPlantBase() = default;

    /**
     * @brief Выполняет расчёт одного дискретного шага объекта управления.
     * @param inputSignal Управляющее воздействие u(tau).
     * @param timeStep Шаг дискретизации времени delta_t (> 0).
     * @return Новое выходное значение y(tau + 1).
     */
    virtual double stepForward(double inputSignal, double timeStep) = 0;

    /**
     * @brief Возвращает текущее состояние объекта y(tau).
     * @return Текущая регулируемая величина.
     */
    virtual double output() const noexcept = 0;

    /**
     * @brief Сбрасывает состояние и внутреннюю историю объекта к начальному значению.
     * @param startOutput Начальное состояние y0.
     */
    virtual void resetState(double startOutput) = 0;

    /**
     * @brief Возвращает текстовое описание математической модели объекта.
     * @return Строковое представление названия модели.
     */
    virtual std::string_view title() const noexcept = 0;
};

/**
 * @class ThirdOrderDelayPlant16
 * @brief Линейная динамическая система 3-го порядка (Вариант 16, Модель 1.6).
 * @details Реализует разностное уравнение: y(tau+1) = a1*y(tau) + a2*y(tau-1) + a3*y(tau-2) + b*u(tau).
 */
class ThirdOrderDelayPlant16 final : public DynamicPlantBase {
public:
    /**
     * @brief Создаёт объект модели 1.6 с заданными коэффициентами.
     * @param a1 Коэффициент при y(tau).
     * @param a2 Коэффициент при y(tau-1).
     * @param a3 Коэффициент при y(tau-2).
     * @param b Коэффициент усиления по управлению u(tau).
     * @param startOutput Начальное состояние y0.
     */
    ThirdOrderDelayPlant16(double a1, double a2, double a3, double b, double startOutput = 0.0);

    double stepForward(double inputSignal, double timeStep) override;
    double output() const noexcept override;
    void resetState(double startOutput) override;
    std::string_view title() const noexcept override;

private:
    double a1_;
    double a2_;
    double a3_;
    double b_;
    double y0_;
    double y1_{0.0};
    double y2_{0.0};
};

/**
 * @class TanhCubicPlant210
 * @brief Нелинейная модель с гиперболическим тангенсом и кубическим входом (Вариант 16, Модель 2.10).
 * @details Реализует уравнение: y(tau+1) = a * tanh(y(tau)) + b * u(tau)^3.
 */
class TanhCubicPlant210 final : public DynamicPlantBase {
public:
    /**
     * @brief Создаёт объект модели 2.10.
     * @param a Коэффициент нелинейной обратной связи tanh(y).
     * @param b Коэффициент усиления по кубическому входу u^3.
     * @param startOutput Начальное состояние y0.
     */
    TanhCubicPlant210(double a, double b, double startOutput = 0.0);

    double stepForward(double inputSignal, double timeStep) override;
    double output() const noexcept override;
    void resetState(double startOutput) override;
    std::string_view title() const noexcept override;

private:
    double a_;
    double b_;
    double y0_;
};

/**
 * @class QuadraticDecayEulerPlant34
 * @brief Дифференциальный объект квадратичного затухания, решаемый методом Эйлера (Модель 3.4).
 * @details Интегрирует ОДУ: dy/dt = -a * y^2 + u (с учётом управляющего притока в замкнутой САУ).
 */
class QuadraticDecayEulerPlant34 final : public DynamicPlantBase {
public:
    /**
     * @brief Создаёт объект модели 3.4.
     * @param a Коэффициент квадратичного затухания.
     * @param startOutput Начальное состояние y0.
     */
    explicit QuadraticDecayEulerPlant34(double a, double startOutput = 0.0);

    double stepForward(double inputSignal, double timeStep) override;
    double output() const noexcept override;
    void resetState(double startOutput) override;
    std::string_view title() const noexcept override;

private:
    double a_;
    double y0_;
};

} // namespace var16_sau
