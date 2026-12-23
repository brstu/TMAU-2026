#pragma once
/**
 * @file Model.h
 * @brief Абстрактная модель объекта управления и три реализации варианта 13.
 */

#include <string>

namespace tmau::as06801 {

/**
 * @brief Базовый абстрактный класс объекта управления.
 *
 * Модель задаёт один шаг дискретного времени: y_{tau+1} = nextStep(...).
 * Наследники реализуют разностные уравнения моделей 1.3, 2.7 и 3.1.
 */
class Model {
public:
    virtual ~Model() = default;

    /**
     * @brief Вычисляет выход на следующем шаге.
     * @param y Текущее значение выхода y_tau.
     * @param previousY Предыдущее значение выхода y_{tau-1} (нужно модели 1.3).
     * @param u Управляющее воздействие u_tau.
     * @param dt Шаг дискретизации (нужен модели 3.1).
     * @return Значение y_{tau+1}.
     */
    virtual double nextStep(double y, double previousY, double u, double dt) const = 0;

    /// @brief Короткий идентификатор модели: "1.3", "2.7" или "3.1".
    virtual std::string id() const = 0;

    /// @brief Название модели для вывода в консоль.
    virtual std::string title() const = 0;
};

/**
 * @brief Model 1.3 — линейная система второго порядка.
 *
 * Разностное уравнение: y_{tau+1} = a1*y_tau + a2*y_{tau-1} + b*u_tau.
 */
class LinearModel13 final : public Model {
public:
    /**
     * @brief Создаёт модель 1.3.
     * @param a1 Коэффициент при y_tau (по умолчанию 0.5).
     * @param a2 Коэффициент при y_{tau-1} (по умолчанию 0.2).
     * @param b Коэффициент при входе u_tau (по умолчанию 0.5).
     * @throws std::invalid_argument Если коэффициент не является конечным числом.
     */
    explicit LinearModel13(double a1 = 0.5, double a2 = 0.2, double b = 0.5);

    double nextStep(double y, double previousY, double u, double dt) const override;
    std::string id() const override;
    std::string title() const override;

    double a1() const { return a1_; }
    double a2() const { return a2_; }
    double gain() const { return b_; }

private:
    double a1_;
    double a2_;
    double b_;
};

/**
 * @brief Model 2.7 — реле с гистерезисом.
 *
 * Разностное уравнение: y_{tau+1} = a*y_tau + b*relay(u_tau, y_tau).
 * Реле принимает +1 при u > eps или (u >= -eps и y > 0), иначе -1.
 */
class RelayModel27 final : public Model {
public:
    /**
     * @brief Создаёт модель 2.7.
     * @param a Коэффициент при y_tau (по умолчанию 0.8).
     * @param b Коэффициент релейного выхода (по умолчанию 0.5).
     * @param epsilon Порог переключения реле, epsilon >= 0 (по умолчанию 0.1).
     * @throws std::invalid_argument При некорректных параметрах.
     */
    explicit RelayModel27(double a = 0.8, double b = 0.5, double epsilon = 0.1);

    /**
     * @brief Значение релейного звена с гистерезисом.
     * @param u Вход реле.
     * @param y Текущий выход объекта.
     * @param epsilon Половина ширины зоны гистерезиса.
     * @return +1 или -1.
     */
    static double relay(double u, double y, double epsilon);

    double nextStep(double y, double previousY, double u, double dt) const override;
    std::string id() const override;
    std::string title() const override;

    double a() const { return a_; }
    double gain() const { return b_; }
    double epsilon() const { return epsilon_; }

private:
    double a_;
    double b_;
    double epsilon_;
};

/**
 * @brief Model 3.1 — линейный распад, расширенный каналом управления.
 *
 * Исходное уравнение ЛР №1: dy/dt = -a*y.
 * Для работы в замкнутом контуре добавлен вход b*u: dy/dt = -a*y + b*u.
 * Метод Эйлера: y_{tau+1} = y_tau + dt*(-a*y_tau + b*u_tau).
 */
class DecayModel31 final : public Model {
public:
    /**
     * @brief Создаёт модель 3.1.
     * @param a Коэффициент распада, a > 0 (по умолчанию 1.0).
     * @param b Коэффициент управляющего входа (по умолчанию 1.0).
     * @throws std::invalid_argument При некорректных параметрах.
     */
    explicit DecayModel31(double a = 1.0, double b = 1.0);

    double nextStep(double y, double previousY, double u, double dt) const override;
    std::string id() const override;
    std::string title() const override;

    double a() const { return a_; }
    double gain() const { return b_; }

private:
    double a_;
    double b_;
};

}  // namespace tmau::as06801
