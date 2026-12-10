#ifndef TASK03_AS06817_LINEAR_MODEL_HPP
#define TASK03_AS06817_LINEAR_MODEL_HPP

#include "model.hpp"

/// @file linear_model.hpp
/// Линейная модель объекта 1.7 (вариант 17, ЛР1).

/// Линейная модель 1.7 — авторегрессионная со вторым порядком по входу:
/// y[t+1] = a*y[t] + b1*u[t] + b2*u[t-1] + b3*u[t-2].
/// Начальные условия: y[0] = y_start, u[-1] = u[-2] = 0.
class LinearModel17 : public Model {
public:
    /// Задаёт коэффициенты a, b1, b2, b3 и начальное условие y[0].
    explicit LinearModel17(double a = 0.7, double b1 = 0.5,
                           double b2 = 0.2, double b3 = 0.1,
                           double y_start = 0.0);

    std::string name() const override;
    double step(double u) override;
    void reset() override;
    double get_y() const override;

    /// Коэффициент a (инерция объекта).
    double get_a() const;
    /// Коэффициент b1 при текущем управлении u[t].
    double get_b1() const;
    /// Коэффициент b2 при u[t-1].
    double get_b2() const;
    /// Коэффициент b3 при u[t-2].
    double get_b3() const;

private:
    double a;
    double b1;
    double b2;
    double b3;
    double y_start;
    double y_curr;
    double u_prev1 = 0.0;
    double u_prev2 = 0.0;
};

#endif
