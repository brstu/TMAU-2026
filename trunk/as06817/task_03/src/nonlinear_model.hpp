#ifndef TASK03_AS06817_NONLINEAR_MODEL_HPP
#define TASK03_AS06817_NONLINEAR_MODEL_HPP

#include "model.hpp"

/// @file nonlinear_model.hpp
/// Нелинейная модель объекта 2.1 (вариант 17, ЛР1).

/// Нелинейная модель 2.1:
/// y[t+1] = a*y[t] - b*y[t-1]^2 + c*u[t] + d*sin(u[t-1]).
/// Начальные условия: y[0] = y[-1] = y_start, u[-1] = 0.
class NonlinearModel21 : public Model {
public:
    /// Задаёт коэффициенты a, b, c, d и начальное условие y[0].
    explicit NonlinearModel21(double a = 0.5, double b = 0.05,
                              double c = 0.8, double d = 0.2,
                              double y_start = 0.0);

    std::string name() const override;
    double step(double u) override;
    void reset() override;
    double get_y() const override;

    /// Коэффициент a при y[t].
    double get_a() const;
    /// Коэффициент b при квадратичном члене y[t-1]^2.
    double get_b() const;
    /// Коэффициент c при управляющем воздействии u[t].
    double get_c() const;
    /// Коэффициент d при нелинейном члене sin(u[t-1]).
    double get_d() const;

private:
    double a;
    double b;
    double c;
    double d;
    double y_start;
    double y_curr;
    double y_prev;
    double u_prev = 0.0;
};

#endif
