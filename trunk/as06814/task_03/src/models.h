#ifndef MODELS_H
#define MODELS_H

/**
 * @file models.h
 * @brief Объявление интерфейса и математических моделей объектов управления (Вариант 14).
 */

#include <vector>
#include <cmath>

/**
 * @class IPlant
 * @brief Базовый абстрактный интерфейс объекта управления (Plant) для САУ.
 */
class IPlant {
public:
    virtual ~IPlant() = default;

    /**
     * @brief Выполняет один дискретный шаг расчёта выходной переменной объекта.
     * @param controlSignal Текущее управляющее воздействие u(tau).
     * @param timeStep Шаг дискретизации по времени delta_t (> 0).
     * @return Новое значение регулируемой переменной y(tau + 1).
     */
    virtual double step(double controlSignal, double timeStep) = 0;

    /**
     * @brief Возвращает текущее состояние объекта y(tau).
     * @return Текущая выходная величина.
     */
    virtual double getOutput() const = 0;

    /**
     * @brief Сбрасывает внутреннее состояние и историю входов объекта к начальному значению.
     * @param initial_state Начальное состояние y0.
     */
    virtual void reset(double initial_state = 0.0) = 0;
};

/**
 * @class LinearModel1_4
 * @brief Линейная дискретная модель с потерями (Вариант 14, Модель 1.4).
 * @details Реализует разностное уравнение: y(tau+1) = a*y(tau) + b*(u(tau) - u(tau-1)).
 */
class LinearModel1_4 : public IPlant {
private:
    double a;
    double b;
    double y_curr = 0.0;
    double u_prev = 0.0;
public:
    /**
     * @brief Конструирует линейную модель 1.4 с заданными коэффициентами.
     * @param a_val Коэффициент инерционности по выходу.
     * @param b_val Коэффициент усиления по управлению.
     */
    LinearModel1_4(double a_val, double b_val);
    ~LinearModel1_4() override = default;

    double step(double controlSignal, double timeStep) override;
    double getOutput() const override;
    void reset(double initial_state = 0.0) override;
};

/**
 * @class NonlinearModel2_8
 * @brief Нелинейная дискретная модель (Вариант 14, Модель 2.8).
 * @details Реализует уравнение:
 *          y(tau+1) = a*y(tau)*(1 - y(tau)) + b*u(tau) + c*sin(y(tau-1)*u(tau)).
 */
class NonlinearModel2_8 : public IPlant {
private:
    double a;
    double b;
    double c;
    double y_curr = 0.0;
    double y_prev = 0.0;
public:
    /**
     * @brief Конструирует нелинейную модель 2.8.
     * @param a_val Коэффициент линейной обратной связи.
     * @param b_val Коэффициент нелинейного члена.
     * @param c_val Коэффициент передачи по каналу управления.
     */
    NonlinearModel2_8(double a_val, double b_val, double c_val);
    ~NonlinearModel2_8() override = default;

    double step(double controlSignal, double timeStep) override;
    double getOutput() const override;
    void reset(double initial_state = 0.0) override;
};

/**
 * @class DiffModel3_2
 * @brief Дифференциальная модель, интегрируемая методом Эйлера (Вариант 14, Модель 3.2).
 * @details Аппроксимирует ОДУ: dy/dt = b*u.
 */
class DiffModel3_2 : public IPlant {
private:
    double b;
    double y_curr = 0.0;
public:
    /**
     * @brief Конструирует дифференциальную модель 3.2.
     * @param b_val Коэффициент эффективности управления.
     */
    explicit DiffModel3_2(double b_val);
    ~DiffModel3_2() override = default;

    double step(double controlSignal, double timeStep) override;
    double getOutput() const override;
    void reset(double initial_state = 0.0) override;
};

#endif // MODELS_H