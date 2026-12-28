#pragma once

#include "Model.h"

// Модель 3.3 (ОДУ 1-го порядка, метод Эйлера):
// dy/dt = -a*y + b*u  =>  y(t+1) = y(t) + dT*(-a*y(t) + b*u(t))
class ODEModel33 : public Model {
private:
    double a_;
    double b_;
    double deltaT_;
    double y0_;
    double yTau_;

public:
    ODEModel33(double a, double b, double deltaT, double y0 = 0.0);

    double step(double u) override;
    void reset() override;

    std::string name() const override;
    std::string csvName() const override;
    std::string equation() const override;

    bool isLinear() const override {
        return true;
    }

    std::vector<std::complex<double>> poles() const override;

    double a() const { return a_; }
    double b() const { return b_; }
    double deltaT() const { return deltaT_; }
};
