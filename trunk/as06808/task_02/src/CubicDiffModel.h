#pragma once

#include "IModel.h"

/**
 * @brief Простое дифференциальное уравнение (модель 3.6), решаемое методом Эйлера.
 *
 * dy/dt = a * y^3 + b * u,
 * y(tau + 1) = y(tau) + dt * (a * y(tau)^3 + b * u(tau)).
 */
class CubicDiffModel final : public IModel {
public:
    CubicDiffModel(double a, double b, double dt);

    double nextY(double yCurr, double yPrev, double u, double uPrev) const override;
    std::string title() const override;

    double a() const { return a_; }
    double b() const { return b_; }
    double dt() const { return dt_; }

private:
    double a_;
    double b_;
    double dt_;
};
