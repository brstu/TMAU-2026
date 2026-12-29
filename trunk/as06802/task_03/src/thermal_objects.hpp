/**
 * @file thermal_objects.hpp
 * @brief Объявление интерфейса и математических моделей объектов управления (Вариант 17).
 */

#pragma once

#include <stdexcept>
#include <string_view>

namespace var17_pid {

/**
 * @class ObjectStateError
 * @brief Исключение при нарушении области допустимых значений параметров или состояния объекта.
 */
class ObjectStateError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @class ThermalObjectBase
 * @brief Базовый полиморфный интерфейс объекта управления для замкнутой САУ.
 */
class ThermalObjectBase {
public:
    virtual ~ThermalObjectBase() = default;

    /**
     * @brief Вычисляет следующее состояние объекта на дискретном шаге.
     * @param controlValue Управляющий сигнал u(tau).
     * @param deltaT Шаг квантования по времени (> 0).
     * @return Новое выходное значение y(tau + 1).
     */
    virtual double advance(double controlValue, double deltaT) = 0;

    /**
     * @brief Возвращает текущую регулируемую величину y(tau).
     * @return Текущее состояние объекта.
     */
    virtual double state() const noexcept = 0;

    /**
     * @brief Сбрасывает состояние и внутреннюю историю объекта к начальному значению.
     * @param initialState Начальное состояние y0.
     */
    virtual void initialize(double initialState) = 0;

    /**
     * @brief Возвращает краткое наименование математической модели объекта.
     * @return Строковое представление модели.
     */
    virtual std::string_view name() const noexcept = 0;
};

/**
 * @class MultiDelayLinearPlant17
 * @brief Линейный дискретный объект с многошаговой историей управления (Вариант 17, Модель 1.7).
 * @details Реализует разностное уравнение: y(tau+1) = a*y(tau) + b1*u(tau) + b2*u(tau-1) + b3*u(tau-2).
 */
class MultiDelayLinearPlant17 final : public ThermalObjectBase {
public:
    /**
     * @brief Создаёт объект модели 1.7.
     * @param a Коэффициент инерционности выхода.
     * @param b1 Коэффициент по текущему управлению u(tau).
     * @param b2 Коэффициент по управлению u(tau-1).
     * @param b3 Коэффициент по управлению u(tau-2).
     * @param initialState Начальное состояние y0.
     */
    MultiDelayLinearPlant17(double a, double b1, double b2, double b3, double initialState = 0.0);

    double advance(double controlValue, double deltaT) override;
    double state() const noexcept override;
    void initialize(double initialState) override;
    std::string_view name() const noexcept override;

private:
    double a_;
    double b1_;
    double b2_;
    double b3_;
    double yCurr_;
    double uHist1_{0.0};
    double uHist2_{0.0};
};

/**
 * @class QuadraticSinePlant21
 * @brief Нелинейный объект с квадратичной обратной связью и гармоническим входом (Вариант 17, Модель 2.1).
 * @details Реализует уравнение: y(tau+1) = a*y(tau) - b*y(tau-1)^2 + c*u(tau) + d*sin(u(tau-1)).
 */
class QuadraticSinePlant21 final : public ThermalObjectBase {
public:
    /**
     * @brief Создаёт объект модели 2.1.
     * @param a Коэффициент при текущем состоянии y(tau).
     * @param b Коэффициент квадратичной обратной связи по y(tau-1)^2.
     * @param c Коэффициент прямого канала управления u(tau).
     * @param d Коэффициент гармонического канала sin(u(tau-1)).
     * @param initialState Начальное состояние y0.
     */
    QuadraticSinePlant21(double a, double b, double c, double d, double initialState = 0.0);

    double advance(double controlValue, double deltaT) override;
    double state() const noexcept override;
    void initialize(double initialState) override;
    std::string_view name() const noexcept override;

private:
    double a_;
    double b_;
    double c_;
    double d_;
    double yCurr_;
    double yPrev_{0.0};
    double uPrev_{0.0};
};

/**
 * @class HarmonicDriveEulerPlant35
 * @brief Дифференциальный объект с гармоническим приводом, решаемый методом Эйлера (Модель 3.5).
 * @details Интегрирует ОДУ: dy/dt = b * sin(u).
 */
class HarmonicDriveEulerPlant35 final : public ThermalObjectBase {
public:
    /**
     * @brief Создаёт объект модели 3.5.
     * @param b Коэффициент интенсивности гармонического воздействия.
     * @param initialState Начальное состояние y0.
     */
    explicit HarmonicDriveEulerPlant35(double b, double initialState = 0.0);

    double advance(double controlValue, double deltaT) override;
    double state() const noexcept override;
    void initialize(double initialState) override;
    std::string_view name() const noexcept override;

private:
    double b_;
    double yCurr_;
};

} // namespace var17_pid
