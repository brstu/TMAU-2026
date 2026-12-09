#pragma once

#include "ModelBase.h"

// Модель 3.4 (вариант 10): dy/dt = -a * y^2 (явный метод Эйлера).
class Model3_4 final : public ControlModel {
public:
    Model3_4(double a, double deltaT, double y0);

    double nextValue(double u) override;
    void reset() override;

    std::string title() const override { return "Модель 3.4"; }
    std::string csvName() const override { return "Model 3.4"; }
    std::string formula() const override;

    double a() const { return a_; }
    double deltaT() const { return deltaT_; }
    double y0() const { return y0_; }

private:
    double a_;
    double deltaT_;
    double y0_;
    double y_;
};
