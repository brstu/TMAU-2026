#pragma once

#include "Model.h"

// Модель 1.1 (линейная 1-го порядка): y(t+1) = a * y(t) + b * u(t)
class LinearModel11 : public Model {
private:
    double a_;
    double b_;
    double y0_;
    double yTau_;

public:
    LinearModel11(double a, double b, double y0 = 0.0);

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
};
