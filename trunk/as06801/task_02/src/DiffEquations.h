#pragma once
// Блок 3. Дифференциальные уравнения, решаемые методом Эйлера.
#include "Model.h"

// Модель 3.5 (гармоническое воздействие): dy/dt = b*sin(u),
// шаг Эйлера y_{τ+1} = y_τ + dt*b*sin(u_τ).
class SineDriveModel final : public Model {
public:
    // dt — шаг интегрирования, dt > 0.
    SineDriveModel(double b, double dt);

    double nextStep(double y, double u) const override;
    std::string id() const override;
    std::string title() const override;

private:
    double b_;
    double dt_;
};
