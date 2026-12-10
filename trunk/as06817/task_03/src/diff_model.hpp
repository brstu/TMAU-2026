#ifndef TASK03_AS06817_DIFF_MODEL_HPP
#define TASK03_AS06817_DIFF_MODEL_HPP

#include "model.hpp"

/// @file diff_model.hpp
/// Дифференциальное уравнение 3.5 (вариант 17, ЛР1).

/// Модель 3.5 — дифференциальное уравнение с синусоидальной нелинейностью:
/// dy/dt = b*sin(u).
/// Интегрируется явным методом Эйлера с шагом dt:
/// y[t+1] = y[t] + dt*b*sin(u[t]).
class DiffModel35 : public Model {
public:
    /// Задаёт коэффициент b, шаг интегрирования dt и начальное y(0).
    explicit DiffModel35(double b = 1.0, double dt = 0.1,
                         double y_start = 0.0);

    std::string name() const override;
    double step(double u) override;
    void reset() override;
    double get_y() const override;

    /// Коэффициент b при sin(u).
    double get_b() const;
    /// Шаг интегрирования dt.
    double get_dt() const;

private:
    double b;
    double dt;
    double y_start;
    double y_curr;
};

#endif
