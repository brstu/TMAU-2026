#pragma once
// Блок 1. Линейные дискретные модели.
#include "Model.h"

// Модель 1.1 (инерционное звено 1-го порядка): y_{τ+1} = a*y_τ + b*u_τ.
class FirstOrderModel final : public Model {
public:
    FirstOrderModel(double a, double b);

    double nextStep(double y, double u) const override;
    std::string id() const override;
    std::string title() const override;

    // Характеристическое уравнение z - a = 0, корень z = a; устойчивость при |a| < 1.
    bool isStable() const override;
    std::string stabilityInfo() const override;

private:
    double a_;
    double b_;
};
