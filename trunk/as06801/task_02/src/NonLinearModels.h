#pragma once
// Блок 2. Нелинейные дискретные модели.
#include "Model.h"

// Модель 2.3 (зона нечувствительности): y_{τ+1} = a*y_τ + b*deadzone(u_τ).
class DeadZoneModel final : public Model {
public:
    // delta — половина ширины зоны, delta >= 0.
    DeadZoneModel(double a, double b, double delta);

    // Выход звена: u - delta при u > delta, 0 внутри зоны, u + delta при u < -delta.
    static double deadZone(double u, double delta);

    double nextStep(double y, double u) const override;
    std::string id() const override;
    std::string title() const override;

private:
    double a_;
    double b_;
    double delta_;
};
